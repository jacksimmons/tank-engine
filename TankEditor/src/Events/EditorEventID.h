#pragma once
#include <Events/EventID.h>


namespace Tank
{
	enum EditorEventID
	{
		TANK_EVENT_HIERARCHY_NODE_SELECTED = TANK_CLIENT_EVENT << 0,
		TANK_EVENT_HIERARCHY_NODE_DELETED = TANK_CLIENT_EVENT << 1
	};
}