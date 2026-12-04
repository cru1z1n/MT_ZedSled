const bool MTZSLabSmoke = false;
const bool MTZSLabConnectedSmoke = false;
const bool MTZSLabDriveSmoke = false;
const bool MTZSLabRearTowSmoke = false;

void main()
{
    if (!MTZSLabSmoke && !MTZSLabDriveSmoke)
    {
        Hive hive = CreateHive();
        if (hive)
            hive.InitOffline();
    }

    GetGame().GetWorld().SetDate(2026, 12, 2, 13, 0);
}

class ZedSledTestMission : MissionServer
{
    protected MT_ZedSled m_Sled;
    protected ZombieBase m_Infected;
    protected PlayerBase m_Rider;
    protected vector m_Start = "4335 0 10172.8";
    protected vector m_Forward = "0 0 1";
    protected vector m_SledBefore;
    protected vector m_InfectedBefore;
    protected vector m_RiderBefore;
    protected vector m_TurnBasis;
    protected float m_TurnDelta;
    protected int m_Tick;
    protected MT_ZedSled m_DriveSled;
    protected PlayerBase m_Driver;
    protected vector m_DriveStart;
    protected vector m_DriveDirection;
    protected vector m_StartReverse;
    protected float m_ForwardDistance;
    protected float m_ReverseDistance;
    protected float m_CoastSpeed;
    protected float m_CoastDistance;
    protected float m_SlopeDrop;
    protected float m_BrakedSpeed;
    protected int m_RearTestStage;
    protected float m_RearTestSince;
    protected float m_RearWalkDistance;
    protected float m_RearSprintDistance;
    protected float m_RearWalkInfectedDistance;
    protected float m_RearSprintInfectedDistance;
    protected float m_RearWalkMode;
    protected float m_RearSprintMode;
    protected vector m_RearMark;
    protected vector m_RearSledMark;
    protected vector m_RearHeading;
    protected int m_SeatTestStage;
    protected float m_SeatTestSince;
    protected vector m_SeatSledMark;
    protected vector m_SeatInfectedMark;
    protected float m_SeatWalkDistance;
    protected float m_SeatSprintDistance;
    protected float m_SeatSprintMode;
    protected float m_NextSprintSample;

    override void OnMissionStart()
    {
        super.OnMissionStart();
        if (MTZSLabSmoke)
            GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(StartSmoke, 2000, false);
        if (MTZSLabDriveSmoke)
            GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(StartDriveSmoke, 2000, false);
        if (MTZSLabRearTowSmoke)
            m_Start = "4291.4 0 10265.5";
    }

    override PlayerBase CreateCharacter(PlayerIdentity identity, vector pos, ParamsReadContext ctx, string characterName)
    {
        return super.CreateCharacter(identity, Ground(m_Start - m_Forward * 1.45), ctx, characterName);
    }

    override void StartingEquipSetup(PlayerBase player, bool clothesChosen)
    {
        EquipSanta(player);
    }

    override void InvokeOnConnect(PlayerBase player, PlayerIdentity identity)
    {
        super.InvokeOnConnect(player, identity);
        if (MTZSLabSmoke || MTZSLabDriveSmoke || !player)
            return;
        if (!MTZSLabConnectedSmoke)
            player.SetAllowDamage(false);
        if (m_Sled)
            return;

        player.SetPosition(Ground(m_Start - m_Forward * 1.45));
        player.SetDirection(m_Forward);
        EquipSanta(player);
        bool spawned = SpawnSledAndInfected();
        if (MTZSLabConnectedSmoke && spawned)
        {
            m_Rider = player;
            Print("[ZedSledTest] Connected smoke begins in 10 seconds.");
            GetGame().GetCallQueue(CALL_CATEGORY_GAMEPLAY).CallLater(StartConnectedSmoke, 10000, false);
        }
        if (MTZSLabRearTowSmoke && spawned)
        {
            // A connected observer keeps the infected within the active simulation bubble.
            // Use a separate driver so neutral keyboard packets cannot override the test.
            player.SetPosition(Ground(m_Start + "4 0 -2"));
            GetGame().GetCallQueue(CALL_CATEGORY_GAMEPLAY).CallLater(StartRearTowSmoke, 3000, false);
        }
    }

    protected void StartRearTowSmoke()
    {
        vector behind = Ground(m_Sled.GetPosition() - m_Forward * 1.2);
        m_Driver = PlayerBase.Cast(GetGame().CreatePlayer(null, "SurvivorM_Mirek", behind, 0, "NONE"));
        if (!m_Driver || !m_Sled.MTZS_StartPush(m_Driver))
        {
            FinishRearTowSmoke(false, "could not start a rear grip");
            return;
        }
        NextRearStage(0);
        GetGame().GetCallQueue(CALL_CATEGORY_GAMEPLAY).CallLater(RearTowSmokeTick, 80, true);
    }

    protected void NextRearStage(int stage)
    {
        m_RearTestStage = stage;
        m_RearTestSince = GetGame().GetTickTime();
        m_RearMark = m_Infected.GetPosition();
        m_RearSledMark = m_Sled.GetPosition();
        m_RearHeading = m_Infected.GetDirection();
    }

    protected void RearTowSmokeTick()
    {
        if (!m_Driver || m_Sled.MTZS_GetPusher() != m_Driver || m_Driver.GetParent() != m_Sled)
        {
            FinishRearTowSmoke(false, "the driver lost the rear grip");
            return;
        }
        float elapsed = GetGame().GetTickTime() - m_RearTestSince;
        DayZInfectedInputController controller = m_Infected.GetInputController();
        if (!controller)
        {
            FinishRearTowSmoke(false, "infected input controller unavailable");
            return;
        }
        float gait = controller.GetMovementSpeed();
        if (m_RearTestStage == 0)
        {
            if (m_Sled.MTZS_GetInfected() == m_Infected)
                NextRearStage(1);
            else if (elapsed > 3)
                FinishRearTowSmoke(false, "forward pushing did not hitch the infected");
            else
                m_Sled.MTZS_SetPushInput(m_Driver, 1, 0, false, false);
            return;
        }
        if (m_Sled.MTZS_GetInfected() != m_Infected)
        {
            Print("[RearTow] Lost rope in stage " + m_RearTestStage + " at " + elapsed + "s; separation " + vector.Distance(m_Sled.GetPosition(), m_Infected.GetPosition()) + "m and native gait " + gait);
            FinishRearTowSmoke(false, "rope came loose before the end of the test");
            return;
        }
        if (m_RearTestStage == 1)
        {
            m_Sled.MTZS_SetPushInput(m_Driver, 0, 1, true, false);
            if (elapsed > 0.65)
            {
                if (m_Sled.MTZS_IsRearTowing() || gait > 0.1 || vector.Distance(m_RearHeading, m_Infected.GetDirection()) > 0.12)
                {
                    FinishRearTowSmoke(false, "grounded steering or sprint affected the infected");
                    return;
                }
                Print("[RearTow] Grounded Shift and steering left the infected parked.");
                NextRearStage(2);
            }
            return;
        }
        if (m_RearTestStage == 2)
        {
            if (!m_Sled.MTZS_IsOnPlatform() && (m_Sled.MTZS_IsRearTowing() || gait > 0.1))
            {
                FinishRearTowSmoke(false, "infected started during the hop");
                return;
            }
            if (m_Sled.MTZS_IsRearTowing())
            {
                m_Sled.MTZS_SetPushInput(m_Driver, 0, 0, false, true);
                Print("[RearTow] Tow engaged at platform phase " + m_Sled.MTZS_GetPlatformPhase());
                NextRearStage(3);
            }
            else if (elapsed > 1.5)
                FinishRearTowSmoke(false, "tow did not engage after landing");
            else
                m_Sled.MTZS_SetPushInput(m_Driver, 0, 0, true, true);
            return;
        }
        if (m_RearTestStage == 3)
        {
            m_Sled.MTZS_SetPushInput(m_Driver, 0, 0, false, true);
            if (elapsed > 0.2)
                m_RearWalkMode = Math.Max(m_RearWalkMode, gait);
            if (elapsed > 2)
            {
                m_RearWalkDistance = vector.Distance(m_RearSledMark, m_Sled.GetPosition());
                m_RearWalkInfectedDistance = vector.Distance(m_RearMark, m_Infected.GetPosition());
                NextRearStage(4);
            }
            return;
        }
        if (m_RearTestStage == 4)
        {
            m_Sled.MTZS_SetPushInput(m_Driver, 0, SprintTestSteering(elapsed), true, true);
            m_RearSprintMode = Math.Max(m_RearSprintMode, gait);
            LogSprintSample("RearTow", elapsed, gait);
            if (!SprintStillFacingForward())
            {
                FinishRearTowSmoke(false, "the infected crawled or reversed during the rear sprint");
                return;
            }
            if (elapsed > 8)
            {
                m_RearSprintDistance = vector.Distance(m_RearSledMark, m_Sled.GetPosition());
                m_RearSprintInfectedDistance = vector.Distance(m_RearMark, m_Infected.GetPosition());
                if (m_RearWalkMode < 0.9 || m_RearWalkMode > 1.1 || m_RearSprintMode < 2.9 || m_RearWalkDistance < 0.35 || m_RearSprintDistance < 16 || m_RearSprintDistance <= m_RearWalkDistance * 4 || m_RearSprintInfectedDistance <= m_RearWalkInfectedDistance * 4)
                {
                    FinishRearTowSmoke(false, "Shift did not sustain a faster tow throughout the sprint");
                    return;
                }
                NextRearStage(5);
            }
            return;
        }
        if (m_RearTestStage == 5)
        {
            m_Sled.MTZS_SetPushInput(m_Driver, -1, 0, true, true);
            // The infected finishes its sprint stride after the stand command.
            // Verify it stays parked by measuring travel after that stride settles.
            if (elapsed <= 0.9)
            {
                m_RearMark = m_Infected.GetPosition();
                m_RearSledMark = m_Sled.GetPosition();
            }
            if (elapsed > 1.45)
            {
                float infectedDrift = vector.Distance(m_RearMark, m_Infected.GetPosition());
                float sledDrift = vector.Distance(m_RearSledMark, m_Sled.GetPosition());
                Print("[RearTow] Braked native gait=" + gait + ", settled sled drift=" + sledDrift + "m and infected drift=" + infectedDrift + "m");
                if (!m_Sled.MTZS_IsRearTowing() || gait > 0.1 || sledDrift > 0.10 || infectedDrift > 0.10)
                {
                    FinishRearTowSmoke(false, "S did not stop the infected while mounted");
                    return;
                }
                NextRearStage(6);
            }
            return;
        }
        if (m_RearTestStage == 6)
        {
            m_Sled.MTZS_SetPushInput(m_Driver, 0, 1, false, true);
            if (elapsed > 1.45)
            {
                float turn = vector.Distance(m_RearHeading, m_Infected.GetDirection());
                Print("[RearTow] Infected heading change=" + turn);
                if (turn < 0.12)
                {
                    FinishRearTowSmoke(false, "A/D did not turn the infected");
                    return;
                }
                m_Sled.MTZS_SetPushInput(m_Driver, 0, 0, true, false);
                NextRearStage(7);
            }
            return;
        }
        m_Sled.MTZS_SetPushInput(m_Driver, 0, 0, true, false);
        if (elapsed > 0.8)
        {
            bool recovered = !m_Sled.MTZS_IsRearTowing() && m_Sled.MTZS_FeetOnGround() && gait < 0.1;
            FinishRearTowSmoke(recovered, "released Space, parked the infected and kept the grip");
        }
    }

    protected void FinishRearTowSmoke(bool pass, string message)
    {
        GetGame().GetCallQueue(CALL_CATEGORY_GAMEPLAY).Remove(RearTowSmokeTick);
        Print("[RearTow] walk metres=" + m_RearWalkDistance + " sprint metres=" + m_RearSprintDistance + " native walk gait=" + m_RearWalkMode + " native sprint gait=" + m_RearSprintMode);
        Print("[RearTow] infected walk metres=" + m_RearWalkInfectedDistance + " infected sprint metres=" + m_RearSprintInfectedDistance);
        Print("[RearTow] Smoke result=" + pass + " " + message);
        if (m_Sled && m_Driver)
            m_Sled.MTZS_StopPush(m_Driver);
        if (pass)
            GetGame().GetCallQueue(CALL_CATEGORY_GAMEPLAY).CallLater(StartSeatSprintSmoke, 250, false);
    }

    protected int SprintTestSteering(float elapsed)
    {
        if (elapsed > 3.5 && elapsed < 4.45)
            return 1;
        if (elapsed > 5.5 && elapsed < 6.35)
            return -1;
        return 0;
    }

    protected bool SprintStillFacingForward()
    {
        return !m_Infected.IsCrawling() && vector.Dot(m_Infected.GetDirection(), m_Sled.GetDirection()) > -0.35;
    }

    protected void LogSprintSample(string test, float elapsed, float gait)
    {
        float now = GetGame().GetTickTime();
        if (now < m_NextSprintSample)
            return;
        m_NextSprintSample = now + 1;
        vector relative = m_Sled.WorldToModel(m_Infected.GetPosition());
        float forward = vector.Dot(m_Infected.GetDirection(), m_Sled.GetDirection());
        DayZInfectedInputController input = m_Infected.GetInputController();
        DayZInfectedCommandMove move = m_Infected.GetCommand_Move();
        bool turning;
        if (move) turning = move.IsTurning();
        float heading = input.GetHeading();
        bool crawling = m_Infected.IsCrawling();
        int recoveries = m_Infected.MTZS_GetTowHeadingRecoveries();
        float course = m_Infected.MTZS_GetTowCourse();
        Print("[" + test + "] sprint " + elapsed + "s sled=" + m_Sled.GetPosition() + " infected=" + relative);
        Print("[" + test + "] gait=" + gait + " forward=" + forward + " crawling=" + crawling);
        Print("[" + test + "] heading=" + heading + " course=" + course + " turning=" + turning + " recoveries=" + recoveries);
    }

    protected void StartSeatSprintSmoke()
    {
        GetGame().ObjectDelete(m_Sled);
        GetGame().ObjectDelete(m_Infected);
        if (!SpawnSledAndInfected())
        {
            FinishSeatSprintSmoke(false, "could not set up a seated tow");
            return;
        }
        m_Driver.SetPosition(Ground(m_Start - m_Forward * 1.45));
        m_Driver.SetDirection(m_Forward);
        if (!m_Sled.MTZS_Push(m_Driver) || m_Sled.MTZS_GetInfected() != m_Infected)
        {
            FinishSeatSprintSmoke(false, "could not hitch the seated test infected");
            return;
        }
        m_Driver.SetPosition(Ground(m_Start + "0.9 0 0.25"));
        if (!m_Sled.MTZS_Board(m_Driver) || m_Sled.MTZS_GetRider() != m_Driver)
        {
            FinishSeatSprintSmoke(false, "could not board the test chair");
            return;
        }
        NextSeatSprintStage(0);
        GetGame().GetCallQueue(CALL_CATEGORY_GAMEPLAY).CallLater(SeatSprintSmokeTick, 80, true);
    }

    protected void NextSeatSprintStage(int stage)
    {
        m_SeatTestStage = stage;
        m_SeatTestSince = GetGame().GetTickTime();
        m_SeatSledMark = m_Sled.GetPosition();
        m_SeatInfectedMark = m_Infected.GetPosition();
    }

    protected void SeatSprintSmokeTick()
    {
        if (m_Sled.MTZS_GetInfected() != m_Infected || m_Sled.MTZS_GetRider() != m_Driver || m_Driver.GetParent() != m_Sled)
        {
            FinishSeatSprintSmoke(false, "the chair lost the rider or infected in stage " + m_SeatTestStage);
            return;
        }
        DayZInfectedInputController controller = m_Infected.GetInputController();
        if (!controller)
        {
            FinishSeatSprintSmoke(false, "the infected lost its input controller");
            return;
        }
        float elapsed = GetGame().GetTickTime() - m_SeatTestSince;
        float gait = controller.GetMovementSpeed();
        if (m_SeatTestStage == 0)
        {
            m_Sled.MTZS_Steer(m_Driver, 0, false, false);
            if (elapsed > 2)
            {
                m_SeatWalkDistance = vector.Distance(m_SeatSledMark, m_Sled.GetPosition());
                if (gait < 0.9 || gait > 1.1 || m_SeatWalkDistance < 0.35)
                {
                    FinishSeatSprintSmoke(false, "the seated walk did not move the sled");
                    return;
                }
                NextSeatSprintStage(1);
            }
            return;
        }
        if (m_SeatTestStage == 1)
        {
            m_Sled.MTZS_Steer(m_Driver, SprintTestSteering(elapsed), false, true);
            m_SeatSprintMode = Math.Max(m_SeatSprintMode, gait);
            LogSprintSample("SeatSprint", elapsed, gait);
            if (!SprintStillFacingForward())
            {
                FinishSeatSprintSmoke(false, "the infected crawled or reversed during the seated sprint");
                return;
            }
            if (elapsed > 8)
            {
                m_SeatSprintDistance = vector.Distance(m_SeatSledMark, m_Sled.GetPosition());
                float infectedDistance = vector.Distance(m_SeatInfectedMark, m_Infected.GetPosition());
                if (m_SeatSprintMode < 2.9 || infectedDistance < 16 || m_SeatSprintDistance < 16 || m_SeatSprintDistance <= m_SeatWalkDistance * 4)
                {
                    FinishSeatSprintSmoke(false, "seated Shift did not sustain a faster tow throughout the sprint");
                    return;
                }
                NextSeatSprintStage(2);
            }
            return;
        }

        m_Sled.MTZS_Steer(m_Driver, 0, true, true);
        if (elapsed <= 0.95)
            m_SeatSledMark = m_Sled.GetPosition();
        if (elapsed > 1.65)
        {
            if (gait > 0.1 || vector.Distance(m_SeatSledMark, m_Sled.GetPosition()) > 0.10)
            {
                FinishSeatSprintSmoke(false, "the seated brake did not stop the infected with Shift held");
                return;
            }
            if (!m_Sled.MTZS_CanParkAndDismount(m_Driver))
            {
                if (elapsed > 3) FinishSeatSprintSmoke(false, "the stopped bare sled never became eligible to park");
                return;
            }
            if (!m_Sled.MTZS_RequestSeatExit(m_Driver) || m_Sled.MTZS_GetRider() || m_Sled.MTZS_GetInfected() != m_Infected || m_Driver.GetParent() == m_Sled)
            {
                FinishSeatSprintSmoke(false, "normal dismount did not retain the same infected on the bare sled");
                return;
            }
            m_Driver.SetPosition(Ground(m_Sled.ModelToWorld("0.85 0 -0.75")));
            m_Driver.SetDirection(m_Sled.GetDirection());
            bool released = m_Sled.MTZS_ReleaseCapture(m_Driver) && !m_Sled.MTZS_GetInfected();
            FinishSeatSprintSmoke(released, "braked and dismounted with the same infected, then freed it from the rear");
        }
    }

    protected void FinishSeatSprintSmoke(bool passed, string message)
    {
        GetGame().GetCallQueue(CALL_CATEGORY_GAMEPLAY).Remove(SeatSprintSmokeTick);
        Print("[SeatSprint] walk metres=" + m_SeatWalkDistance + " sprint metres=" + m_SeatSprintDistance + " native sprint gait=" + m_SeatSprintMode);
        Print("[SeatSprint] Smoke result=" + passed + " " + message);
    }

    protected vector Ground(vector position)
    {
        position[1] = GetGame().SurfaceY(position[0], position[2]);
        return position;
    }

    protected bool EquipSlot(PlayerBase player, string slot, string type)
    {
        EntityAI current = player.FindAttachmentBySlotName(slot);
        if (current && current.GetType() == type)
            return true;
        if (current)
            GetGame().ObjectDelete(current);

        EntityAI item = player.GetInventory().CreateAttachmentEx(type, InventorySlots.GetSlotIdFromString(slot));
        if (!item)
        {
            Print("[ZedSledTest] Could not equip " + type + " in " + slot);
            return false;
        }
        return true;
    }

    protected bool EquipSanta(PlayerBase player)
    {
        bool hat = EquipSlot(player, "Headgear", "SantasHat");
        bool beard = EquipSlot(player, "Mask", "SantasBeard");
        bool sweater = EquipSlot(player, "Body", "Sweater_ChristmasRed");
        bool pants = EquipSlot(player, "Legs", "TrackSuitPants_Red");
        bool boots = EquipSlot(player, "Feet", "CombatBoots_Black");
        bool gloves = EquipSlot(player, "Gloves", "WoolGloves_ChristmasRed");
        bool equipped = hat && beard && sweater && pants && boots && gloves;
        Print("[ZedSledTest] Santa outfit equipped=" + equipped);
        return equipped;
    }

    protected bool SpawnSledAndInfected()
    {
        bool captureDemo = !MTZSLabSmoke && !MTZSLabConnectedSmoke && !MTZSLabRearTowSmoke;
        string sledType = "MT_ZedSled";
        float infectedDistance = 2.5;
        if (captureDemo)
        {
            sledType = "MT_ZedSledCapture";
            infectedDistance = 6.2;
        }
        m_Sled = MT_ZedSled.Cast(GetGame().CreateObjectEx(sledType, Ground(m_Start), ECE_PLACE_ON_SURFACE | ECE_SETUP));
        if (!m_Sled)
        {
            Print("[ZedSledTest] Could not spawn MT_ZedSled");
            return false;
        }
        m_Sled.SetDirection(m_Forward);
        if (!m_Sled.GetInventory().CreateAttachment("HumanSteakMeat"))
        {
            Print("[ZedSledTest] Could not fit bait to the demo sled.");
            return false;
        }
        if (captureDemo)
        {
            m_Sled.GetInventory().CreateAttachment("MediumGasCanister");
            m_Sled.GetInventory().CreateAttachment("CarBattery");
            m_Sled.GetInventory().CreateAttachment("XmasLights");
        }

        vector infectedPosition = Ground(m_Start + m_Forward * infectedDistance);
        string infectedType = "ZmbM_CitizenASkinny_Blue";
        if (MTZSLabRearTowSmoke) infectedType = "ZmbM_HermitSkinny_Red";
        m_Infected = ZombieBase.Cast(GetGame().CreateObjectEx(infectedType, infectedPosition, ECE_PLACE_ON_SURFACE | ECE_INITAI));
        if (!m_Infected)
        {
            Print("[ZedSledTest] Could not spawn an infected");
            return false;
        }
        m_Infected.SetDirection(m_Forward);
        if (MTZSLabSmoke)
            m_Infected.SetRequiredSimulation(true);
        else
        {
            AIAgent agent = m_Infected.GetAIAgent();
            if (agent)
                agent.SetKeepInIdle(true);

            DayZInfectedInputController controller = m_Infected.GetInputController();
            if (controller)
                controller.OverrideMovementSpeed(true, DayZInfectedConstantsMovement.MOVEMENTSTATE_IDLE);
        }
        Print("[ZedSledTest] Spawned sled at " + m_Sled.GetPosition() + " and infected at " + m_Infected.GetPosition());
        return true;
    }

    protected void StartSmoke()
    {
        m_Rider = PlayerBase.Cast(GetGame().CreatePlayer(null, "SurvivorM_Mirek", Ground(m_Start - m_Forward * 1.45), 0, "NONE"));
        if (!m_Rider || !EquipSanta(m_Rider) || !SpawnSledAndInfected())
        {
            FinishSmoke(false, "could not set up synthetic rider or scene");
            return;
        }

        BeginSmokeRide();
    }

    protected bool PlaceDriveRig(vector start, vector direction)
    {
        m_DriveStart = Ground(start);
        m_DriveDirection = direction;
        m_DriveSled = MT_ZedSled.Cast(GetGame().CreateObjectEx("MT_ZedSled", m_DriveStart, ECE_SETUP | ECE_PLACE_ON_SURFACE));
        vector behind = Ground(m_DriveStart - direction * 1.2);
        if (!m_Driver)
            m_Driver = PlayerBase.Cast(GetGame().CreatePlayer(null, "SurvivorM_Mirek", behind, 0, "NONE"));
        if (!m_DriveSled || !m_Driver)
            return false;
        m_DriveSled.SetDirection(direction);
        m_DriveSled.SetPosition(m_DriveStart);
        m_Driver.SetPosition(behind);
        m_Driver.SetDirection(direction);
        return m_DriveSled.MTZS_StartPush(m_Driver);
    }

    protected void StartDriveSmoke()
    {
        if (!PlaceDriveRig(m_Start, m_Forward))
        {
            FinishDriveSmoke(false, "could not grip the chair on the flat lane");
            return;
        }
        GetGame().GetCallQueue(CALL_CATEGORY_GAMEPLAY).CallLater(DriveSmokeTick, 100, true);
    }

    protected void DriveSmokeTick()
    {
        m_Tick++;
        if (m_Tick > 93)
        {
            CheckDriveHitch();
            return;
        }
        if (!m_DriveSled || m_DriveSled.MTZS_GetPusher() != m_Driver)
        {
            FinishDriveSmoke(false, "the rear grip was released during the test");
            return;
        }
        if (m_Tick <= 20)
        {
            m_DriveSled.MTZS_SetPushInput(m_Driver, 1, 0, false, false);
            return;
        }
        if (m_Tick == 21)
        {
            m_StartReverse = m_DriveSled.GetPosition();
            m_ForwardDistance = vector.Dot(m_StartReverse - m_DriveStart, m_DriveDirection);
        }
        if (m_Tick <= 41)
        {
            m_DriveSled.MTZS_SetPushInput(m_Driver, -1, 0, false, false);
            return;
        }
        if (m_Tick == 42)
        {
            m_ReverseDistance = vector.Dot(m_StartReverse - m_DriveSled.GetPosition(), m_DriveDirection);
            m_DriveSled.MTZS_StopPush(m_Driver);
            if (m_DriveSled.MTZS_GetPusher() || m_ForwardDistance < 1 || m_ReverseDistance < 0.55)
            {
                FinishDriveSmoke(false, "forward or reverse movement was too short, or grip failed to release");
                return;
            }
            // This Chernarus grass lane was surveyed during the shopping trolley slope tests.
            if (!PlaceDriveRig("5558 0 4451", "0.928308 0 -0.371811"))
            {
                FinishDriveSmoke(false, "could not grip the chair on the downhill lane");
                return;
            }
        }
        if (m_Tick <= 67)
        {
            m_DriveSled.MTZS_SetPushInput(m_Driver, 0, 0, false, true);
            m_CoastSpeed = Math.Max(m_CoastSpeed, m_DriveSled.MTZS_GetSpeed());
            return;
        }
        if (m_Tick == 68)
        {
            vector bottom = m_DriveSled.GetPosition();
            m_CoastDistance = vector.Dot(bottom - m_DriveStart, m_DriveDirection);
            m_SlopeDrop = m_DriveStart[1] - bottom[1];
            bool platform = m_DriveSled.MTZS_IsOnPlatform() && m_DriveSled.MTZS_GetPlatformPhase() > 0.95;
            if (!platform || m_CoastDistance < 1.0 || m_SlopeDrop < 0.35 || m_CoastSpeed < 1.0)
            {
                FinishDriveSmoke(false, "holding Space did not coast downhill on the rear skis");
                return;
            }
        }
        if (m_Tick <= 83)
        {
            m_DriveSled.MTZS_SetPushInput(m_Driver, -1, 0, false, true);
            return;
        }
        if (m_Tick == 84)
            m_BrakedSpeed = Math.AbsFloat(m_DriveSled.MTZS_GetSpeed());
        if (m_Tick <= 92)
        {
            m_DriveSled.MTZS_SetPushInput(m_Driver, 0, 0, false, false);
            return;
        }
        bool leftPlatform = !m_DriveSled.MTZS_IsOnPlatform() && m_DriveSled.MTZS_GetPlatformPhase() < 0.05;
        m_DriveSled.MTZS_StopPush(m_Driver);
        if (!leftPlatform || m_DriveSled.MTZS_GetPusher() || m_BrakedSpeed >= 0.8)
        {
            FinishDriveSmoke(false, "could not brake, step down or release the grip");
            return;
        }
        if (!PlaceDriveRig(m_Start + "6 0 0", m_Forward))
        {
            FinishDriveSmoke(false, "could not grip the chair in the hitch lane");
            return;
        }
        vector ahead = Ground(m_DriveStart + m_Forward * 2.70);
        m_Infected = ZombieBase.Cast(GetGame().CreateObjectEx("ZmbM_CitizenASkinny_Blue", ahead, ECE_PLACE_ON_SURFACE | ECE_INITAI));
        if (!m_Infected)
        {
            FinishDriveSmoke(false, "could not place a hitch target");
            return;
        }
        m_Infected.SetDirection(m_Forward);
        AIAgent agent = m_Infected.GetAIAgent();
        if (agent)
            agent.SetKeepInIdle(true);
    }

    protected void CheckDriveHitch()
    {
        if (m_DriveSled.MTZS_GetInfected() == m_Infected)
        {
            bool retained = m_DriveSled.MTZS_GetPusher() == m_Driver && m_Driver.GetParent() == m_DriveSled;
            m_DriveSled.MTZS_StopPush(m_Driver);
            bool parked = m_DriveSled.MTZS_GetInfected() == m_Infected && !m_DriveSled.MTZS_GetPusher();
            m_Driver.SetPosition(Ground(m_DriveSled.MTZS_GetPushOrigin()));
            bool regripped = parked && m_DriveSled.MTZS_StartPush(m_Driver);
            m_DriveSled.MTZS_StopPush(m_Driver);
            Print("[ZedSledDrive] Hitch kept the grip=" + retained + " parked the infected=" + parked + " and could regrip=" + regripped);
            FinishDriveSmoke(retained && parked && regripped, "manual drive, Space hop/coast, brake, hitch and regrip");
        }
        else if (m_Tick > 116 || m_DriveSled.MTZS_GetPusher() != m_Driver)
            FinishDriveSmoke(false, "forward input did not hitch the standing infected");
        else
            m_DriveSled.MTZS_SetPushInput(m_Driver, 1, 0, false, false);
    }

    protected void FinishDriveSmoke(bool passed, string result)
    {
        GetGame().GetCallQueue(CALL_CATEGORY_GAMEPLAY).Remove(DriveSmokeTick);
        Print("[ZedSledDrive] Forward=" + m_ForwardDistance + " reverse=" + m_ReverseDistance + " coast=" + m_CoastDistance + " drop=" + m_SlopeDrop + " peak=" + m_CoastSpeed + " braked=" + m_BrakedSpeed);
        Print("[ZedSledDrive] Smoke result=" + passed + " " + result);
        int exitCode = 1;
        if (passed)
            exitCode = 0;
        GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(GetGame().RequestExit, 300, false, exitCode);
    }

    protected void StartConnectedSmoke()
    {
        if (!m_Rider || !m_Rider.GetIdentity() || !m_Rider.IsAlive())
        {
            FinishSmoke(false, "the connected test rider is unavailable");
            return;
        }

        m_Rider.SetPosition(Ground(m_Start - m_Forward * 1.45));
        BeginSmokeRide();
    }

    protected void BeginSmokeRide()
    {
        m_Rider.SetDirection(m_Forward);
        if (!m_Sled.MTZS_Push(m_Rider) || m_Sled.MTZS_GetInfected() != m_Infected)
        {
            Print("[ZedSledTest] Push attempt rider=" + m_Rider.GetPosition() + " sled=" + m_Sled.GetPosition() + " infected=" + m_Infected.GetPosition());
            FinishSmoke(false, "push did not hitch the test infected");
            return;
        }

        m_Rider.SetPosition(Ground(m_Start + "0.9 0 0.25"));
        if (!m_Sled.MTZS_Board(m_Rider) || m_Sled.MTZS_GetRider() != m_Rider)
        {
            FinishSmoke(false, "boarding did not assign the test rider");
            return;
        }

        m_SledBefore = m_Sled.GetPosition();
        m_InfectedBefore = m_Infected.GetPosition();
        m_RiderBefore = m_Rider.GetPosition();
        LogMotion();
        GetGame().GetCallQueue(CALL_CATEGORY_GAMEPLAY).CallLater(SmokeDrive, 250, true);
    }

    protected void LogMotion()
    {
        DayZInfectedInputController controller = m_Infected.GetInputController();
        float controllerSpeed = -1;
        if (controller)
            controllerSpeed = controller.GetMovementSpeed();
        Print("[ZedSledTest] Tick " + m_Tick + " sled=" + m_Sled.GetPosition() + " infected=" + m_Infected.GetPosition() + " rider=" + m_Rider.GetPosition());
        Print("[ZedSledTest] Linked infected=" + (m_Sled.MTZS_GetInfected() == m_Infected) + " rider=" + (m_Sled.MTZS_GetRider() == m_Rider) + " parent=" + (m_Rider.GetParent() == m_Sled));
        Print("[ZedSledTest] Infected speed=" + controllerSpeed + " move command=" + (m_Infected.GetCommand_Move() != null) + " velocity=" + GetVelocity(m_Infected) + " direction=" + m_Infected.GetDirection());
    }

    protected void SmokeDrive()
    {
        m_Tick++;
        if (MTZSLabSmoke)
            m_Infected.SetRequiredSimulation(true);
        if (m_Sled.MTZS_GetInfected() != m_Infected || m_Sled.MTZS_GetRider() != m_Rider)
        {
            LogMotion();
            FinishSmoke(false, "sled lost the infected or rider while towing");
            return;
        }

        if (m_Tick % 4 == 0)
            LogMotion();
        if (m_Tick <= 12)
        {
            m_Sled.MTZS_Steer(m_Rider, 0, false);
            return;
        }
        if (m_Tick == 13)
            m_TurnBasis = m_Infected.GetDirection();
        if (m_Tick <= 24)
        {
            m_Sled.MTZS_Steer(m_Rider, 1, false);
            m_TurnDelta = Math.Max(m_TurnDelta, vector.Distance(m_TurnBasis, m_Infected.GetDirection()));
            return;
        }

        float sledDistance = vector.Distance(m_SledBefore, m_Sled.GetPosition());
        float infectedDistance = vector.Distance(m_InfectedBefore, m_Infected.GetPosition());
        float riderDistance = vector.Distance(m_RiderBefore, m_Rider.GetPosition());
        m_Sled.MTZS_Dismount(m_Rider);
        bool dismounted = !m_Sled.MTZS_GetRider() && !m_Sled.MTZS_GetInfected();
        Print("[ZedSledTest] Travel metres sled=" + sledDistance + " infected=" + infectedDistance + " rider=" + riderDistance);
        Print("[ZedSledTest] Heading change=" + m_TurnDelta + " dismounted=" + dismounted + " rider parent cleared=" + (m_Rider.GetParent() != m_Sled));
        FinishSmoke(sledDistance > 0.8 && infectedDistance > 0.8 && riderDistance > 0.8 && m_TurnDelta > 0.1 && dismounted, "tow, steering and dismount");
    }

    protected void FinishSmoke(bool passed, string detail)
    {
        GetGame().GetCallQueue(CALL_CATEGORY_GAMEPLAY).Remove(SmokeDrive);
        int exitCode = 0;
        if (!passed)
            exitCode = 1;
        Print("[ZedSledTest] Smoke result=" + passed + " " + detail);
        if (MTZSLabSmoke)
            GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(GetGame().RequestExit, 300, false, exitCode);
    }
}

Mission CreateCustomMission(string path)
{
    return new ZedSledTestMission();
}
