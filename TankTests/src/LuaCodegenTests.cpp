#include <doctest/doctest.h>
#include <fstream>
#include <sstream>
#include <Scripting/LuaCodegen.h>
#include <Scripting/UserTypes.h>


namespace
{
	using namespace Tank;


	std::string readFile(const fs::path &path)
	{
		std::ifstream file(path, std::ios::binary);
		std::stringstream contents;
		contents << file.rdbuf();
		return contents.str();
	}


	const LuaDocs::Class *findClass(const LuaDocs::Api &api, const std::string &name)
	{
		for (const LuaDocs::Class &cls : api.classes)
		{
			if (cls.name == name) return &cls;
		}
		return nullptr;
	}
}


TEST_SUITE("LuaCodegen")
{
	// The docs come from the same calls as the bindings, so everything documented must be bound.
	TEST_CASE("Everything described by the Lua API is bound")
	{
		sol::state lua;
		const LuaDocs::Api api = UserTypes::bind(lua, nullptr);

		REQUIRE_FALSE(api.classes.empty());
		for (const LuaDocs::Class &cls : api.classes)
		{
			CAPTURE(cls.name);
			sol::object type = lua[cls.name];
			REQUIRE(type.valid());
			REQUIRE(type.get_type() == sol::type::table);

			sol::table table = type.as<sol::table>();
			for (const auto *functions : { &cls.methods, &cls.staticFunctions })
			{
				for (const LuaDocs::Function &function : *functions)
				{
					CAPTURE(function.name);
					CHECK_FALSE(function.overloads.empty());
					CHECK(table[function.name].get_type() == sol::type::function);
				}
			}
		}

		REQUIRE_FALSE(api.enums.empty());
		for (const LuaDocs::Enum &enm : api.enums)
		{
			CAPTURE(enm.name);
			for (const LuaDocs::EnumValue &value : enm.values)
			{
				CAPTURE(value.name);
				CHECK(lua[enm.name][value.name].get<long long>() == value.value);
			}
		}

		for (const LuaDocs::Variable &global : api.globals)
		{
			CAPTURE(global.name);
			CHECK(global.name == "entity");
		}
	}

	TEST_CASE("The Lua API describes Time, with its delta and time since Play mode started")
	{
		const LuaDocs::Api api = UserTypes::describe();

		const LuaDocs::Class *time = findClass(api, "Time");
		REQUIRE(time != nullptr);
		REQUIRE(time->staticFields.size() == 2);
		CHECK(time->staticFields[0].name == "delta");
		CHECK(time->staticFields[0].type == "number");
		CHECK(time->staticFields[1].name == "since_play_started");
		CHECK(time->staticFields[1].type == "number");
	}

	TEST_CASE("Generates a valid Lua file for each class and enum, and the globals")
	{
		const LuaDocs::Api api = UserTypes::describe();
		const auto files = LuaCodegen::generate(api);

		CHECK(files.size() == api.classes.size() + api.enums.size() + 1);
		CHECK(files.contains("globals.lua"));

		sol::state lua;
		for (const auto &[name, contents] : files)
		{
			CAPTURE(name);
			CHECK(contents.starts_with("---@meta\n"));
			CHECK(lua.load(contents).valid());
		}
	}

	TEST_CASE("Generates LuaLS annotations for classes")
	{
		LuaDocs::Api api;
		api.classes.push_back({
			.name = "Thing",
			.description = "A thing.",
			.constructors = { { {}, "Thing" }, { { { "size", "number" } }, "Thing" } },
			.fields = { { "size", "number", "Its size." } },
			.methods = {
				{ "grow", "Grows it.", { { { { "amount", "number" } } }, { { { "other", "Thing" } }, "boolean" } } }
			},
			.operators = { { "add", "Thing", "Thing" }, { "unm", "", "Thing" }, { "", "Thing", "boolean" } },
			.staticFields = { { "count", "integer" } },
			.staticFunctions = { { "find", "", { { { { "name", "string" } }, "Thing?" } } } },
		});

		const std::string thing = LuaCodegen::generate(api).at("Thing.lua");
		CAPTURE(thing);

		CHECK(thing.contains("--- A thing.\n---@class Thing\n"));
		CHECK(thing.contains("---@overload fun(): Thing\n"));
		CHECK(thing.contains("---@overload fun(size: number): Thing\n"));
		CHECK(thing.contains("---@field size number Its size.\n"));
		CHECK(thing.contains("---@field count integer\n"));
		CHECK(thing.contains("---@operator add(Thing): Thing\n"));
		CHECK(thing.contains("---@operator unm: Thing\n"));
		CHECK(thing.contains("Thing = {}\n"));
		// Operators LuaLS can't describe are left out.
		CHECK(thing.find("---@operator", thing.find("---@operator unm") + 1) == std::string::npos);

		// Methods: the first overload's params, then the other overloads.
		CHECK(thing.contains(
			"--- Grows it.\n"
			"---@param amount number\n"
			"---@overload fun(self: Thing, other: Thing): boolean\n"
			"function Thing:grow(amount) end\n"));
		CHECK(thing.contains(
			"---@param name string\n"
			"---@return Thing?\n"
			"function Thing.find(name) end\n"));
	}

	TEST_CASE("Generates LuaLS annotations for enums and globals")
	{
		LuaDocs::Api api;
		api.enums.push_back({ "Colour", "A colour.", { { "Red", 0 }, { "Blue", 2 } } });
		api.globals.push_back({ "favourite", "Colour", "The best colour." });

		const auto files = LuaCodegen::generate(api);

		CHECK(files.at("Colour.lua").contains("--- A colour.\n---@enum Colour\nColour = {\n\tRed = 0,\n\tBlue = 2,\n}\n"));
		CHECK(files.at("globals.lua").contains("--- The best colour.\n---@type Colour\nfavourite = nil\n"));
	}

	TEST_CASE("Writes the docs into a folder, removing stale docs and leaving unchanged docs alone")
	{
		const fs::path dir = fs::temp_directory_path() / "TankTests-LuaDocs";
		fs::remove_all(dir);
		fs::create_directories(dir);
		std::ofstream(dir / "Removed.lua") << "---@meta\n";
		std::ofstream(dir / "notes.txt") << "Not a doc";

		REQUIRE(LuaCodegen::writeDocs(dir));

		const auto expected = LuaCodegen::generate(UserTypes::describe());
		for (const auto &[name, contents] : expected)
		{
			CAPTURE(name);
			CHECK(readFile(dir / name) == contents);
		}
		CHECK(expected.contains("Vec3.lua"));
		CHECK(expected.contains("Time.lua"));
		CHECK_FALSE(fs::exists(dir / "Removed.lua"));
		CHECK(fs::exists(dir / "notes.txt"));

		// Unchanged files aren't rewritten.
		const auto writeTime = fs::file_time_type::clock::now() - std::chrono::hours(1);
		fs::last_write_time(dir / "Vec3.lua", writeTime);
		REQUIRE(LuaCodegen::writeDocs(dir));
		CHECK(fs::last_write_time(dir / "Vec3.lua") == writeTime);

		fs::remove_all(dir);
	}
}
