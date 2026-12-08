#pragma once


namespace Tank
{
	class Entity;
	class Scene;


	class TANK_API SceneSerialisation
	{
	public:
		static void serialise(json &outData, Scene &scene);
		static void deserialise(const json &data, Scene &outScene);
	};
}