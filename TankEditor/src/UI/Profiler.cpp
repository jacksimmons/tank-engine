#include <functional>
#include <unordered_map>
#include <Components/Components.h>
#include <Components/Interfaces/MeshContainer.h>
#include <Scene/Scene.h>
#include <Scene/GameEntity.h>
#include <Texture.h>
#include <Utils/Flip.h>
#include "Profiler.h"
#include "Static/Time.h"
#include "Colours.h"


namespace Tank
{
	/// Adds the meshes held by component T (if the node has one) to the memory map.
	template <class T>
	static void addMeshMem(std::unordered_map<std::string, int> &memMap, GameEntity *node, const std::string &keyPrefix)
	{
		if (!node->hasComponent<T>()) return;

		for (const auto *mesh : node->getComponent<T>().getMeshes())
		{
			const auto &vertices = mesh->getVertices();
			const auto &indices = mesh->getIndices();
			memMap[keyPrefix + "Mesh"] += vertices.size() * sizeof(Vertex);
			memMap[keyPrefix + "Mesh"] += indices.size() * sizeof(unsigned);
		}
	}


	static void addNodeMem(std::unordered_map<std::string, int> &memMap, GameEntity *node, const std::string &keyPrefix = "")
	{
		memMap[keyPrefix + "Node"] += sizeof(*node);
		memMap[keyPrefix + "Node"] += sizeof(TransformComponent);

		addMeshMem<SpriteComponent>(memMap, node, keyPrefix);
		addMeshMem<ModelComponent>(memMap, node, keyPrefix);
	}
}


namespace Tank::Editor
{
	const WindowOpts WINDOW_OPTS = {
		ImGuiWindowFlags_None,
		true,
		false
	};


	Profiler_::Profiler_(entt::entity handle, Scene *scene)
		: Window(handle, scene, WINDOW_OPTS)
	{
	}


	void Profiler_::drawPanel()
	{
		ImGui::TextColored(Colour::TITLE, "Frame Delta");
		{
			ImGui::Text(std::format("{} (FPS: {})", Time::getFrameDelta(), 1 / Time::getFrameDelta()).c_str());
		}

		ImGui::TextColored(Colour::TITLE, "Memory");
		{
			std::unordered_map<std::string, int> memoryMap;

			// Count memory usage of editor-only nodes: the children of this window's parent.
			GameEntity *editor = transform().getParent();
			if (editor)
			{
				for (const auto &child : editor->transform())
				{
					addNodeMem(memoryMap, child.get(), "Editor:");
				}
			}

			// Count memory usage of textures
			for (const auto &texture : Texture::getLoadedTextures())
			{
				auto tex = texture.get();
				memoryMap["Texture"] += sizeof(tex);
				memoryMap["Texture"] += tex->width() * tex->height() * tex->numChannels() * tex->depth();
			}

			// Count memory usage of the active scene's entity tree.
			if (Scene::s_activeScene && Scene::s_activeScene->root())
			{
				std::function<void(GameEntity *)> countNode = [&memoryMap, &countNode](GameEntity *node)
				{
					addNodeMem(memoryMap, node);
					for (const auto &child : node->transform())
					{
						countNode(child.get());
					}
				};
				countNode(Scene::s_activeScene->root());
			}

			auto flipped = Utils::flipMap(memoryMap);
			for (auto it = flipped.begin(); it != flipped.end(); ++it)
			{
				ImGui::Text(std::format("{}: {} KB", it->second, it->first / 1000.0f).c_str());
			}
		}
	}
}
