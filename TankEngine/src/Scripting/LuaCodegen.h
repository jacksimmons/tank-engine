#pragma once


/// @brief A description of the engine's Lua API: every class, enum and global it binds.
/// Glue records it as each item is bound, so it always matches the bindings.
namespace Tank::LuaDocs
{
	/// @brief A named, typed value: a parameter, field or global.
	/// Types are LuaLS types, e.g. "number", "string", "Vec3", or "GameEntity?" (which may be nil).
	struct Variable
	{
		std::string name;
		std::string type;
		std::string description = "";
	};

	using Params = std::vector<Variable>;

	/// @brief One way of calling a function.
	struct Signature
	{
		Params params;
		/// @brief The return type, or empty if nothing is returned.
		std::string returns = "";
	};

	/// @brief A function, with one signature per overload.
	struct Function
	{
		std::string name;
		std::string description;
		std::vector<Signature> overloads;
	};

	/// @brief An operator (metamethod) of a class.
	struct Operator
	{
		/// @brief The LuaLS operator name, e.g. "add" or "unm".
		/// Empty if LuaLS can't describe it (e.g. __eq), in which case it isn't documented.
		std::string name;
		/// @brief The type of the right-hand operand, or empty for unary operators.
		std::string operand;
		std::string returns;
	};

	struct Class
	{
		std::string name;
		std::string description;
		/// @brief Each way of constructing an instance, by calling the class: `Name(...)`.
		std::vector<Signature> constructors;
		/// @brief Instance fields: `instance.field`.
		std::vector<Variable> fields;
		/// @brief Instance methods: `instance:method(...)`.
		std::vector<Function> methods;
		std::vector<Operator> operators;
		/// @brief Fields of the class itself: `Name.field`.
		std::vector<Variable> staticFields;
		/// @brief Functions of the class itself: `Name.function(...)`.
		std::vector<Function> staticFunctions;
	};

	struct EnumValue
	{
		std::string name;
		long long value;
	};

	struct Enum
	{
		std::string name;
		std::string description;
		std::vector<EnumValue> values;
	};

	struct Api
	{
		std::vector<Class> classes;
		std::vector<Enum> enums;
		std::vector<Variable> globals;
	};
}


/// @brief Generates documentation (type hints) of the Lua API, for the Lua language server (LuaLS).
namespace Tank::LuaCodegen
{
	/// @brief The folder the docs are written to, in a project's folder.
	inline constexpr const char *DOCS_DIR = "TankLuaDocs";

	/// @brief Generates LuaLS definition files (---@meta) for `api`.
	/// Returns each file's contents, by file name: one file per class and per enum, and globals.lua.
	TANK_API std::map<std::string, std::string> generate(const LuaDocs::Api &api);

	/// @brief Writes the docs of the engine's whole Lua API into `dir` (creating it if needed).
	/// Files are only rewritten if they've changed. Any other .lua files in `dir` are removed, as they
	/// document things which are no longer bound.
	/// Returns whether this succeeded (errors are logged).
	TANK_API bool writeDocs(const fs::path &dir);
}
