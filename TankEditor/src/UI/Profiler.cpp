#include <functional>
#include <unordered_map>
#include <Components/Components.h>
#include <Components/Interfaces/MeshContainer.h>
#include <Scene/Scene.h>
#include <Scene/GameEntity.h>
#include <Texture.h>
#include <Static/ProcessMemory.h>
#include <Utils/Flip.h>
#include "Profiler.h"
#include "Static/Time.h"
#include "Colours.h"


namespace Tank
{
	/// Adds the CPU-side (rather than GPU-side) copies of the meshes held by component T (if the node has one) to the memory map.
	template <class T>
	static void addMeshMem(std::unordered_map<std::string, std::size_t> &memMap, GameEntity *node, const std::string &keyPrefix)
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


	static void addNodeMem(std::unordered_map<std::string, std::size_t> &memMap, GameEntity *node, const std::string &keyPrefix = "")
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
			ImGui::TextUnformatted(std::format("{} (FPS: {})", Time::getFrameDelta(), 1 / Time::getFrameDelta()).c_str());
		}

		ImGui::TextColored(Colour::TITLE, "Process Memory");
		{
			// Measured by the OS, so includes everything: the engine, editor, scripts, drivers, libraries...
			if (const auto usage = ProcessMemory::get())
			{
				ImGui::TextUnformatted(std::format("{}: {}", ProcessMemory::RESIDENT_NAME, ProcessMemory::formatBytes(usage->residentBytes)).c_str());
				ImGui::TextUnformatted(std::format("Peak {}: {}", ProcessMemory::RESIDENT_NAME, ProcessMemory::formatBytes(usage->peakResidentBytes)).c_str());
			}
			else
			{
				ImGui::Text("Unavailable");
			}
		}

		ImGui::TextColored(Colour::TITLE, "Estimated Data Sizes");
		{
			std::unordered_map<std::string, std::size_t> memoryMap;

			// Count memory usage of editor-only nodes: the children of this window's parent.
			GameEntity *editor = transform().getParent();
			if (editor)
			{
				for (const auto &child : editor->transform())
				{
					addNodeMem(memoryMap, child.get(), "Editor:");
				}
			}

			// Count memory usage of loaded (model) textures: the objects, and their texels on the GPU.
			for (const auto &texture : Texture::getLoadedTextures())
			{
				memoryMap["Texture"] += sizeof(Texture);
				memoryMap["Texture"] += texture->estimateGpuBytes();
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

			// Largest first
			auto flipped = Utils::flipMap(memoryMap);
			for (auto it = flipped.rbegin(); it != flipped.rend(); ++it)
			{
				ImGui::TextUnformatted(std::format("{}: {}", it->second, ProcessMemory::formatBytes(it->first)).c_str());
			}
		}
	}
}
