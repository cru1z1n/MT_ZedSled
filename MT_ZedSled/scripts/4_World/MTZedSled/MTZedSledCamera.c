modded class DayZPlayerCameraBase
{
    protected MT_ZedSled m_MTZS_ViewSled;
    protected float m_MTZS_Yaw, m_MTZS_Pitch, m_MTZS_LastLook;

    protected void MTZS_UpdateView(float dt, DayZPlayerCameraResult result, bool thirdPerson)
    {
        PlayerBase player = PlayerBase.Cast(m_pPlayer);
        MT_ZedSled sled;
        if (player && player.IsAlive() && !player.IsUnconscious())
            sled = player.MTZS_GetLinkedSled();
        if (!sled)
        {
            m_MTZS_ViewSled = null;
            return;
        }

        vector heading = sled.GetDirection();
        float grade = Math.Asin(Math.Clamp(heading[1], -1, 1)) * Math.RAD2DEG;
        float neutral = Math.Clamp(-8.0 + grade * 0.65, -35, 20);
        float now = GetGame().GetTickTime();
        if (m_MTZS_ViewSled != sled)
        {
            m_MTZS_ViewSled = sled;
            m_MTZS_Yaw = 0;
            m_MTZS_Pitch = neutral;
        }
        vector look = m_pInput.GetAimDelta(dt) * Math.RAD2DEG;
        if (m_pInput.CameraIsTracking())
        {
            vector tracking = m_pInput.GetTracking() * Math.RAD2DEG;
            m_MTZS_Yaw = tracking[0];
            m_MTZS_Pitch = tracking[1];
            m_MTZS_LastLook = now;
        }
        else if (Math.AbsFloat(look[0]) + Math.AbsFloat(look[1]) > 0.01)
        {
            m_MTZS_Yaw += look[0];
            m_MTZS_Pitch += look[1];
            m_MTZS_LastLook = now;
        }
        else if (!m_pInput.CameraIsFreeLook() && now - m_MTZS_LastLook > 0.8)
        {
            float restore = Math.Clamp(dt * 4, 0, 1);
            m_MTZS_Yaw = Math.Lerp(m_MTZS_Yaw, 0, restore);
            m_MTZS_Pitch = Math.Lerp(m_MTZS_Pitch, neutral, restore);
        }

        // Heading follows the ski tips. Keep the horizon upright as the
        // chassis banks and preserve the stock camera's FOV, NV and near clip.
        m_MTZS_Yaw = Math.Clamp(m_MTZS_Yaw, -155, 155);
        m_MTZS_Pitch = Math.Clamp(m_MTZS_Pitch, -70, 60);
        heading[1] = 0;
        heading.Normalize();
        Math3D.DirectionAndUpMatrix(heading, vector.Up, result.m_OwnerTM);
        result.m_OwnerTM[3] = player.GetPosition();
        result.m_bOwnerTMOverride = true;
        result.m_fUseHeading = 0;
        result.m_fPositionModelSpace = 1;
        result.m_bUpdateEveryFrame = true;
        result.m_iDirectBone = -1;
        result.m_iDirectBoneMode = 0;
        result.m_CollisionIgnoreEntity = sled;
        Math3D.YawPitchRollMatrix(Vector(m_MTZS_Yaw, m_MTZS_Pitch, 0), result.m_CameraTM);
        int headID = player.GetBoneIndexByName("Head");
        vector offset = "0 1.42 0";
        if (headID != -1)
            offset = player.GetBonePositionWS(headID) - player.GetPosition();
        vector head = Vector(vector.Dot(offset, result.m_OwnerTM[0]), offset[1], vector.Dot(offset, heading));

        if (thirdPerson)
        {
            float shoulder = 0.36;
            if (!m_pInput.Camera3rdIsRightShoulder())
                shoulder = -shoulder;
            result.m_CameraTM[3] = head + Vector(shoulder, 0.23, 0.20);
            result.m_fDistance = 2.65;
            result.m_fPredictCollisionRadius = 0.43;
        }
        else
        {
            // Inside-camera culling hides a linked sled along with the owner's
            // head. Place the eye outside the face on large side/back glances.
            result.m_fInsideCamera = 0;
            vector flatLook = result.m_CameraTM[2];
            flatLook[1] = 0;
            flatLook.Normalize();
            float turn = Math.Clamp((Math.AbsFloat(m_MTZS_Yaw) - 15) / 50.0, 0, 1);
            vector neutralEye = head + "0 0.075 0.14";
            vector glanceEye = head + flatLook * 0.23;
            glanceEye[1] = neutralEye[1];
            result.m_CameraTM[3] = vector.Lerp(neutralEye, glanceEye, turn * turn * (3 - 2 * turn));
            result.m_fDistance = 0;
        }
    }
};

modded class DayZPlayerCamera3rdPersonErc
{
    override void OnUpdate(float pDt, out DayZPlayerCameraResult pOutResult)
    {
        super.OnUpdate(pDt, pOutResult);
        MTZS_UpdateView(pDt, pOutResult, true);
    }
};

modded class DayZPlayerCamera1stPerson
{
    override void OnUpdate(float pDt, out DayZPlayerCameraResult pOutResult)
    {
        super.OnUpdate(pDt, pOutResult);
        MTZS_UpdateView(pDt, pOutResult, false);
    }
};
