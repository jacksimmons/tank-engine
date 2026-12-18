-- Moves its entity with W, A, S and D, and makes the camera follow it.

-- Units per second
local speed = 30

function Update()
    local keys = entity.key_input
    local displace = Vec3()

    if keys:get_key_state(KeyCode.W) == KeyState.Held then
        displace.z = 1
    end
    if keys:get_key_state(KeyCode.S) == KeyState.Held then
        displace.z = -1
    end

    -- Model is rotated 180 on z-axis
    if keys:get_key_state(KeyCode.A) == KeyState.Held then
        displace.x = 1
    end
    if keys:get_key_state(KeyCode.D) == KeyState.Held then
        displace.x = -1
    end

    -- Move at the same speed, whatever the frame rate
    local pos = entity.transform.translation + displace * (speed * Time.delta)
    entity.transform.translation = pos

    local cam = Scene.current.active_camera
    if cam then
        cam:set_pos(pos - Vec3(10, -10, 30))
    end
end
