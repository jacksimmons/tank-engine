#pragma once
#include <sol/sol.hpp>
#include <Log.h>
#include "LuaCodegen.h"


namespace Tank
{
	template <class T>
	class GlueClass;


	/// @brief Binds C++ to Lua (with sol2), and records a description of everything it binds (a LuaDocs::Api),
	/// which LuaCodegen turns into docs.
	/// Each item is bound and described by the same call, so the docs can't drift from the bindings.
	///
	/// Think of it as "Glue::X = I want to Glue some X"; e.g. "I want to Glue a new class".
	class Glue
	{
	private:
		sol::state &m_lua;
		LuaDocs::Api &m_api;
	public:
		Glue(sol::state &lua, LuaDocs::Api &api) : m_lua(lua), m_api(api) {}

		/// @brief Binds the C++ type `T` as a Lua class named `name`. Add its members with the returned GlueClass.
		template <class T>
		GlueClass<T> newClass(const std::string &name, const std::string &description)
		{
			m_api.classes.push_back({ .name = name, .description = description });
			// Lua scripts construct instances by calling the class (see GlueClass::constructors).
			return GlueClass<T>(m_lua.new_usertype<T>(name), m_api, m_api.classes.size() - 1);
		}

		/// @brief Binds a (read-only) table of named values, e.g. Glue::newEnum("Colour", "...", {{ "Red", 0 }, { "Blue", 1 }}).
		template <class E>
		void newEnum(const std::string &name, const std::string &description,
			std::initializer_list<std::pair<std::string_view, E>> values)
		{
			LuaDocs::Enum docs = { .name = name, .description = description };
			for (const auto &[key, value] : values)
			{
				docs.values.push_back({ std::string(key), static_cast<long long>(value) });
			}
			m_api.enums.push_back(std::move(docs));

			m_lua.new_enum(name, values);
		}

		/// @brief Binds a global variable.
		template <class V>
		void global(const std::string &name, const std::string &type, const std::string &description, V &&value)
		{
			m_api.globals.push_back({ name, type, description });
			m_lua[name] = std::forward<V>(value);
		}
	};


	/// @brief Binds the members of a Lua class, which binds the C++ type `T`.
	/// Each function returns this GlueClass, so that calls can be chained.
	template <class T>
	class GlueClass
	{
		friend class Glue;
	private:
		sol::usertype<T> m_type;
		LuaDocs::Api &m_api;
		/// @brief The index of this class's docs, in m_api.classes (which may be resized as more classes are added).
		size_t m_index;

		GlueClass(sol::usertype<T> type, LuaDocs::Api &api, size_t index) : m_type(std::move(type)), m_api(api), m_index(index) {}

		LuaDocs::Class &docs() { return m_api.classes[m_index]; }

		/// @brief Binds `functions` (as overloads, if there are several) to `key`.
		template <class Key, class ...Fs>
		void bindFunctions(Key key, const std::string &name, size_t signatureCount, Fs &&...functions)
		{
			static_assert(sizeof...(Fs) > 0, "A function needs a C++ function to bind.");
			if (signatureCount != sizeof...(Fs))
			{
				TE_CORE_ERROR(std::format("Glue > {}.{} has {} signature(s), but {} function(s).",
					docs().name, name, signatureCount, sizeof...(Fs)));
			}

			if constexpr (sizeof...(Fs) == 1) m_type[key] = (std::forward<Fs>(functions), ...);
			else m_type[key] = sol::overload(std::forward<Fs>(functions)...);
		}
	public:
		/// @brief Makes the class callable, to construct an instance: `Name(...)`.
		/// Each factory is a function returning a `T`, described by the params at the same index.
		template <class ...Fs>
		GlueClass &constructors(std::vector<LuaDocs::Params> params, Fs &&...factories)
		{
			static_assert(sizeof...(Fs) > 0, "A constructor needs a C++ function to bind.");
			if (params.size() != sizeof...(Fs))
			{
				TE_CORE_ERROR(std::format("Glue > {}'s constructors have {} set(s) of params, but {} function(s).",
					docs().name, params.size(), sizeof...(Fs)));
			}

			for (LuaDocs::Params &constructorParams : params)
			{
				docs().constructors.push_back({ std::move(constructorParams), docs().name });
			}
			m_type[sol::call_constructor] = sol::factories(std::forward<Fs>(factories)...);
			return *this;
		}

		/// @brief Binds an instance field: a member pointer, or a sol::property or sol::readonly_property.
		template <class M>
		GlueClass &field(const std::string &name, const std::string &type, const std::string &description, M &&member)
		{
			docs().fields.push_back({ name, type, description });
			m_type[name] = std::forward<M>(member);
			return *this;
		}

		/// @brief Binds a field of the class itself, e.g. a sol::var, or a sol::property of functions without a `self`.
		template <class M>
		GlueClass &staticField(const std::string &name, const std::string &type, const std::string &description, M &&value)
		{
			docs().staticFields.push_back({ name, type, description });
			m_type[name] = std::forward<M>(value);
			return *this;
		}

		/// @brief Binds an instance method, called with `instance:name(...)`.
		/// Each function is an overload, described by the signature at the same index (excluding the instance).
		template <class ...Fs>
		GlueClass &method(const std::string &name, const std::string &description,
			std::vector<LuaDocs::Signature> signatures, Fs &&...functions)
		{
			bindFunctions(name, name, signatures.size(), std::forward<Fs>(functions)...);
			docs().methods.push_back({ name, description, std::move(signatures) });
			return *this;
		}

		/// @brief Binds a function of the class itself, called with `Name.name(...)`.
		/// Each function is an overload, described by the signature at the same index.
		template <class ...Fs>
		GlueClass &staticFunction(const std::string &name, const std::string &description,
			std::vector<LuaDocs::Signature> signatures, Fs &&...functions)
		{
			bindFunctions(name, name, signatures.size(), std::forward<Fs>(functions)...);
			docs().staticFunctions.push_back({ name, description, std::move(signatures) });
			return *this;
		}

		/// @brief Binds an operator (a metamethod).
		/// `operand` is the type of the right-hand operand, or empty for unary operators.
		template <class F>
		GlueClass &op(sol::meta_function metaFunction, const std::string &operand, const std::string &returns, F &&function)
		{
			docs().operators.push_back({ luaLSOperatorName(metaFunction), operand, returns });
			m_type[metaFunction] = std::forward<F>(function);
			return *this;
		}

		/// @brief The name LuaLS uses for an operator (in ---@operator), or empty if it has none (e.g. __eq).
		static std::string luaLSOperatorName(sol::meta_function metaFunction)
		{
			switch (metaFunction)
			{
			case sol::meta_function::addition: return "add";
			case sol::meta_function::subtraction: return "sub";
			case sol::meta_function::multiplication: return "mul";
			case sol::meta_function::division: return "div";
			case sol::meta_function::floor_division: return "idiv";
			case sol::meta_function::modulus: return "mod";
			case sol::meta_function::power_of: return "pow";
			case sol::meta_function::unary_minus: return "unm";
			case sol::meta_function::concatenation: return "concat";
			case sol::meta_function::length: return "len";
			case sol::meta_function::call: return "call";
			default: return "";
			}
		}
	};
}
