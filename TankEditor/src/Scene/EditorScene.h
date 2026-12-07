#pragma once
#include <concepts>
#include <type_traits>
#include <memory>
#include <string>
#include <utility>
#include <Scene/Scene.h>
#include <Entity/EditorEntity.h>


namespace Tank::Editor
{
	/// <summary>
	/// Satisfied by any concrete (non-abstract) class derived from EditorEntity.
	/// </summary>
	template <typename T>
	concept EditorEntityType = std::derived_from<T, EditorEntity> && !std::is_abstract_v<T>;

	class EditorScene : public Scene
	{
	public:
		/// <summary>
		/// Creates an editor entity of type T. T is constructed as
		/// T(Scene &, const std::string &name, Args...) and given the
		/// NameComponent and TransformComponent every editor entity needs.
		/// </summary>
		template <EditorEntityType T, typename... Args>
		std::unique_ptr<T> createEditorEntity(const std::string &name, Args &&...args)
		{
			// `new` rather than make_unique: make_unique would need the constructor to be public,
			// but window constructors are private and grant access to EditorScene by friendship.
			auto entity = std::unique_ptr<T>(new T(createHandle(), this, std::forward<Args>(args)...));

			attachBaseComponents(*entity, name);

			return entity;
		}
	};
}
