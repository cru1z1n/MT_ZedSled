void main()
{
    Hive hive = CreateHive();
    if (hive)
        hive.InitOffline();
    GetGame().GetWorld().SetDate(2026,6,21,12,15);
    Weather weather = GetGame().GetWeather();
    weather.MissionWeather(true);
    weather.GetRain().SetLimits(0,0);
    weather.GetRain().Set(0,0,86400);
    weather.GetOvercast().Set(0.12,0,86400);
    weather.GetFog().Set(0,0,86400);
}

class ZedSledCaptureSmoke : MissionServer
{
    protected vector m_Origin = "4291.4 0 10265.5";
    protected MT_ZedSledCapture m_Sled;
    protected ZombieBase m_Target;
    protected PlayerBase m_Observer;
    protected PlayerBase m_Operator;
    protected int m_Stage;
    protected float m_Started;
    protected float m_ReelDistance;
    protected vector m_Mark;
    protected vector m_HandoffOrigin;
    protected bool m_ObservedSprint;
    protected bool m_ParkRejectedInMotion;
    protected int m_StartupChecks;
    protected int m_InitialShot, m_StaggerBeforeMoving;
    protected float m_HealthBeforeCapture;
    protected ComponentEnergyManager m_Gas;
    protected ComponentEnergyManager m_Battery;

    protected vector Floor(vector position)
    {
        position[1] = GetGame().SurfaceY(position[0],position[2]);
        return position;
    }

    override PlayerBase CreateCharacter(PlayerIdentity identity, vector pos, ParamsReadContext ctx, string characterName)
    {
        return super.CreateCharacter(identity,Floor(m_Origin + "-4 0 -2"),ctx,characterName);
    }

    override void InvokeOnConnect(PlayerBase player, PlayerIdentity identity)
    {
        super.InvokeOnConnect(player,identity);
        if (m_Observer || !player)
            return;
        m_Observer = player;
        player.SetAllowDamage(false);
        player.SetPosition(Floor(m_Origin + "-4 0 -2"));
        player.SetDirection("0.7 0 1");
        GetGame().GetCallQueue(CALL_CATEGORY_GAMEPLAY).CallLater(StartCapture,2500,false);
    }

    protected void StartCapture()
    {
        vector rear = Floor(m_Origin + "0 0 -1.25");
        m_Sled = MT_ZedSledCapture.Cast(GetGame().CreateObjectEx("MT_ZedSledCapture",Floor(m_Origin),ECE_PLACE_ON_SURFACE | ECE_SETUP));
        m_Operator = PlayerBase.Cast(GetGame().CreatePlayer(null,"SurvivorM_Mirek",rear,0,"NONE"));
        if (!m_Sled || !m_Operator)
        {
            Finish(false,"could not create capture scene");
            return;
        }
        m_Operator.SetAllowDamage(false);
        m_Sled.SetPosition(Floor(m_Origin));
        m_Sled.SetDirection("0 0 1");
        m_Operator.SetPosition(Floor(m_Sled.ModelToWorld("0 0 -1.25")));
        m_Operator.SetDirection(m_Sled.GetDirection());
        GetGame().GetCallQueue(CALL_CATEGORY_GAMEPLAY).CallLater(CheckCaptureStart,2200,false);
    }

    protected bool CradleAligned()
    {
        if (!m_Sled.MemoryPointExists("capture_yoke_park") || !m_Sled.MemoryPointExists("capture_yoke_clear") || !m_Sled.MemoryPointExists("capture_line_guide") || !m_Sled.MemoryPointExists("capture_muzzle")) return false;
        vector park = m_Sled.GetMemoryPointPos("capture_yoke_park");
        vector clearPoint = m_Sled.GetMemoryPointPos("capture_yoke_clear");
        vector guide = m_Sled.GetMemoryPointPos("capture_line_guide");
        vector muzzle = m_Sled.WorldToModel(m_Sled.MTZS_GetCaptureLineOrigin());
        Print("[CaptureSmoke] Actual sled model cradle=" + park + " straight exit=" + clearPoint + " guide=" + guide + " muzzle=" + muzzle);
        return vector.Distance(park,"0 0.611 1.245") < 0.012 && vector.Distance(clearPoint,"0 0.611 1.745") < 0.012 && vector.Distance(guide,"0 0.611 0.930") < 0.012 && vector.Distance(guide,muzzle) < 0.017;
    }

    protected bool ShotCount(int count)
    {
        return m_Sled.MTZS_GetCaptureShotSerial() == ((m_InitialShot + count) % 128);
    }

    protected void CheckCaptureStart()
    {
        bool gripOffered = m_Sled.MTZS_CanPush(m_Operator);
        bool fireOffered = m_Sled.MTZS_CanFireCapture(m_Operator);
        bool latched = m_Sled.MTZS_IsSpringLatchClosed();
        Print("[CaptureSmoke] Initial stage=" + m_Sled.MTZS_GetBuildStage() + " sled=" + m_Sled.GetPosition() + " operator local=" + m_Sled.WorldToModel(m_Operator.GetPosition()) + " grip=" + gripOffered + " fire=" + fireOffered + " latch=" + latched);
        if (!gripOffered || !fireOffered || latched)
        {
            m_StartupChecks++;
            if (m_StartupChecks < 3 && !latched)
            {
                m_Operator.SetPosition(Floor(m_Sled.ModelToWorld("0 0 -1.25")));
                GetGame().GetCallQueue(CALL_CATEGORY_GAMEPLAY).CallLater(CheckCaptureStart,600,false);
                return;
            }
            Finish(false,"the centre rear did not offer both grip and parked fire before a target was in range");
            return;
        }
        if (!CradleAligned())
        {
            Finish(false,"the installed model lacked the straight muzzle cradle and forward cable guide");
            return;
        }
        m_InitialShot = m_Sled.MTZS_GetCaptureShotSerial();
        Print("[CaptureSmoke] Parked fire and grip were both available from the centre rear before spawning a target.");

        vector muzzleLane = Floor(m_Sled.ModelToWorld("0 0 6.2"));
        m_Target = ZombieBase.Cast(GetGame().CreateObjectEx("ZmbM_HermitSkinny_Red",muzzleLane,ECE_PLACE_ON_SURFACE | ECE_INITAI));
        if (!m_Target)
        {
            Finish(false,"could not create the capture target");
            return;
        }
        m_Target.SetDirection(m_Sled.GetDirection());
        AIAgent agent = m_Target.GetAIAgent();
        if (agent) agent.SetKeepInIdle(true);
        DayZInfectedInputController infectedInput = m_Target.GetInputController();
        if (infectedInput) infectedInput.OverrideMovementSpeed(true,0);
        m_HealthBeforeCapture = m_Target.GetHealth("","Health");
        if (m_Sled.MTZS_FireCapture(m_Operator) || m_Sled.MTZS_GetCaptureTarget() || !ShotCount(0))
        {
            Finish(false,"the harpoon fired without a gas canister");
            return;
        }

        ItemBase canister = ItemBase.Cast(m_Sled.GetInventory().CreateAttachment("MediumGasCanister"));
        if (!canister || m_Sled.FindAttachmentBySlotName("GasCanister") != canister || !canister.HasEnergyManager())
        {
            Finish(false,"the original DayZ gas canister could not be mounted");
            return;
        }
        m_Gas = canister.GetCompEM();
        m_Gas.SetEnergy(19);
        if (m_Sled.MTZS_FireCapture(m_Operator) || m_Sled.MTZS_GetCaptureTarget() || !ShotCount(0) || Math.AbsFloat(m_Gas.GetEnergy() - 19) > 0.01)
        {
            Finish(false,"a low gas canister still fired or lost pressure without firing");
            return;
        }
        m_Target.SetPosition(Floor(m_Sled.ModelToWorld("0 0 -6.2")));
        m_Gas.SetEnergy(39);
        if (m_Sled.MTZS_FireCapture(m_Operator) || m_Sled.MTZS_HasCaptureLine() || !ShotCount(1) || Math.AbsFloat(m_Gas.GetEnergy() - 19) > 0.01)
        {
            Finish(false,"a clear missed shot did not use exactly one gas charge");
            return;
        }
        m_Gas.SetEnergy(60);
        Print("[CaptureSmoke] Missing or low gas prevented an aligned shot, and a miss cost one charge.");

        EntityAI battery = m_Sled.GetInventory().CreateAttachment("CarBattery");
        if (!battery || !m_Sled.GetInventory().CreateAttachment("XmasLights") || !battery.HasEnergyManager())
        {
            Finish(false,"stock Christmas lights or car battery could not be fitted");
            return;
        }
        m_Battery = battery.GetCompEM();
        m_Battery.SetEnergy(10);
        if (!m_Sled.MTZS_SwitchChristmasLights(m_Operator) || !m_Sled.MTZS_ChristmasLightsOn())
        {
            Finish(false,"the fitted Christmas lights would not switch on");
            return;
        }
        Next(7);
        GetGame().GetCallQueue(CALL_CATEGORY_GAMEPLAY).CallLater(Tick,80,true);
    }

    protected void StartMovingShot()
    {
        if (m_Sled.MTZS_CanFireFromGrip(m_Operator) || !m_Sled.MTZS_StartPush(m_Operator))
        {
            Finish(false,"a grip shot could be used without an owner, or the centre rear could not be gripped");
            return;
        }
        Next(0);
    }

    protected void Next(int stage)
    {
        m_Stage = stage;
        m_Started = GetGame().GetTickTime();
        if (m_Target) m_Mark = m_Target.GetPosition();
    }

    protected void Tick()
    {
        float elapsed = GetGame().GetTickTime() - m_Started;
        if (m_Stage == 7)
        {
            if (elapsed < 3) return;
            m_Target.SetPosition(Floor(m_Sled.ModelToWorld("0 0 6.2")));
            m_Target.SetDirection(m_Sled.GetDirection());
            if (!m_Sled.MTZS_FireCapture(m_Operator) || m_Sled.MTZS_GetCaptureTarget() != m_Target || m_Sled.MTZS_IsSpringLatchClosed() || !ShotCount(2) || Math.AbsFloat(m_Gas.GetEnergy() - 40) > 0.01)
            {
                Finish(false,"the parked shot failed to deploy once to the aligned infected");
                return;
            }
            Next(14);
            return;
        }
        if (m_Stage == 14)
        {
            if (elapsed < 1.30) return;
            m_Operator.SetPosition(Floor(m_Sled.ModelToWorld("0.85 0 -0.75")));
            if (!m_Sled.MTZS_ReleaseCapture(m_Operator) || m_Sled.MTZS_HasCaptureLine() || m_Sled.MTZS_GetInfected() || !m_Target.MTZS_AvailableForTow() || !ShotCount(2))
            {
                Finish(false,"cutting the parked shot failed to release the original target and return the clasp");
                return;
            }
            m_Target.SetPosition(Floor(m_Sled.ModelToWorld("0 0 -6.2")));
            m_Target.GetAIAgent().SetKeepInIdle(true);
            m_Target.GetInputController().OverrideMovementSpeed(true,0);
            m_Operator.SetPosition(Floor(m_Sled.ModelToWorld("0 0 -1.25")));
            Next(15);
            return;
        }
        if (m_Stage == 15)
        {
            if (elapsed < 1.8) return;
            m_StaggerBeforeMoving = m_Target.MTZS_GetCaptureStaggerCount();
            Print("[CaptureSmoke] Dry triggers emitted zero shots. The paid miss and early-release hit each emitted one. The same infected and grip are available again.");
            StartMovingShot();
            return;
        }
        if (m_Stage == 0)
        {
            m_Sled.MTZS_SetPushInput(m_Operator,1,0,false,false);
            if (elapsed < 0.65)
                return;
            float before = m_Sled.MTZS_GetSpeed();
            bool canFire = m_Sled.MTZS_CanFireFromGrip(m_Operator);
            if (before <= 0.12 || !canFire)
            {
                Print("[CaptureSmoke] grip eligibility=" + canFire + " speed=" + before + " feet planted=" + m_Sled.MTZS_FeetOnGround());
                Finish(false,"did not reach the moving-grip firing state");
                return;
            }
            m_Target.SetPosition(Floor(m_Sled.ModelToWorld("0 0 6.2")));
            m_Target.SetDirection(m_Sled.GetDirection());
            if (!m_Sled.MTZS_TryFireFromGrip(m_Operator))
            {
                Print("[CaptureSmoke] eligible moving shot at " + before + " m/s, target " + m_Sled.WorldToModel(m_Target.GetPosition()) + " ready=" + m_Target.MTZS_AvailableForTow());
                Finish(false,"the held-handle pull was not accepted while moving");
                return;
            }
            if (m_Sled.MTZS_GetCaptureTarget() || m_Sled.MTZS_TryFireFromGrip(m_Operator) || !ShotCount(2) || Math.AbsFloat(m_Gas.GetEnergy() - 40) > 0.01)
            {
                Finish(false,"the lever pull fired early, used gas early, or accepted a duplicate request");
                return;
            }
            Print("[CaptureSmoke] Started the lever pull from a moving grip at " + before + " m/s.");
            Next(17);
            return;
        }
        if (m_Stage == 17)
        {
            m_Sled.MTZS_SetPushInput(m_Operator,1,0,false,false);
            if (!ShotCount(3))
            {
                if (elapsed > 1.4 || m_Sled.MTZS_HasCaptureLine() || m_Target.MTZS_GetCaptureStaggerCount() != m_StaggerBeforeMoving || Math.AbsFloat(m_Gas.GetEnergy() - 40) > 0.01)
                    Finish(false,"the winding lever did not wait for one server discharge");
                return;
            }
            if (m_Sled.MTZS_GetCaptureTarget() != m_Target || m_Sled.MTZS_GetInfected() || m_Sled.MTZS_IsSpringLatchClosed() || Math.AbsFloat(m_Gas.GetEnergy() - 20) > 0.01 || m_Target.MTZS_GetCaptureStaggerCount() != m_StaggerBeforeMoving)
            {
                Finish(false,"the discharge did not use one charge and begin capture before the impact reaction");
                return;
            }
            Next(6);
            m_Mark = m_Sled.GetPosition();
            return;
        }
        if (m_Stage == 6)
        {
            m_Sled.MTZS_SetPushInput(m_Operator,1,0,false,false);
            if (elapsed < 0.65)
                return;
            float sledDrift = vector.Distance(m_Mark,m_Sled.GetPosition());
            if (sledDrift > 0.10 || m_Sled.MTZS_GetCaptureTarget() != m_Target || m_Sled.MTZS_GetPusher() != m_Operator || m_Operator.GetParent() != m_Sled)
            {
                Print("[CaptureSmoke] held-handle sled moved " + sledDrift + "m after firing.");
                Finish(false,"grip or line was lost instead of parking the sled");
                return;
            }
            Print("[CaptureSmoke] The shot parked the sled and kept the grip and line.");
            m_Sled.MTZS_StopPush(m_Operator);
            m_Operator.SetPosition(Floor(m_Sled.ModelToWorld("0.85 0 -0.75")));
            if (m_Sled.MTZS_GetCaptureTarget() != m_Target)
            {
                Finish(false,"releasing the grip discarded the capture line");
                return;
            }
            Next(1);
            return;
        }
        if (m_Stage == 1)
        {
            if (elapsed < 1.15)
                return;
            if (!m_Sled.MTZS_ChristmasLightsOn() || m_Battery.GetEnergy() >= 9.98)
            {
                Finish(false,"the lit Christmas strand did not draw from the fitted car battery");
                return;
            }
            m_Battery.SetEnergy(0.02);
            int staggerCount = m_Target.MTZS_GetCaptureStaggerCount();
            float damage = m_HealthBeforeCapture - m_Target.GetHealth("","Health");
            Print("[CaptureSmoke] Native stagger count=" + staggerCount + " damage=" + damage);
            if (staggerCount - m_StaggerBeforeMoving != 1 || Math.AbsFloat(damage) > 0.01)
            {
                Finish(false,"the catch did not play a single non-damaging native stagger");
                return;
            }
            m_Sled.MTZS_SetPushInput(m_Operator,0,0,false,true);
            if (m_Sled.MTZS_IsCaptureReeling())
            {
                Finish(false,"an operator standing beside the winch could reel without the rear grip");
                return;
            }
            m_Operator.SetPosition(Floor(m_Sled.ModelToWorld("0 0 -1.25")));
            if (!m_Sled.MTZS_StartPush(m_Operator))
            {
                Finish(false,"the live capture line prevented regripping the rear handles");
                return;
            }
            Print("[CaptureSmoke] Standing beside the winch could not reel. The rear handles remained available with a live line.");
            Next(2);
            return;
        }
        if (m_Stage == 2)
        {
            m_Sled.MTZS_SetPushInput(m_Operator,0,0,false,true);
            if (m_Sled.MTZS_GetPusher() != m_Operator || m_Operator.GetParent() != m_Sled || !m_Sled.MTZS_FeetOnGround())
            {
                Finish(false,"holding Space on a capture line lost the rear grip or started a ski hop");
                return;
            }
            m_ReelDistance = vector.Distance(m_Mark,m_Target.GetPosition());
            if (m_ReelDistance > 0.5)
            {
                m_Sled.MTZS_SetPushInput(m_Operator,0,0,false,false);
                Next(3);
            }
            else if (elapsed > 6 || (elapsed > 0.50 && !m_Sled.MTZS_IsCaptureReeling()))
            {
                Print("[CaptureSmoke] reel progress=" + m_ReelDistance + " target=" + m_Target.GetPosition());
                Finish(false,"infected could not approach while winding");
            }
            return;
        }
        if (m_Stage == 3)
        {
            m_Sled.MTZS_SetPushInput(m_Operator,0,0,false,false);
            if (elapsed < 0.65)
            {
                m_Mark = m_Target.GetPosition();
                return;
            }
            if (elapsed < 1.15)
                return;
            if (m_Sled.MTZS_ChristmasLightsOn())
            {
                Finish(false,"the Christmas lights stayed on after draining the battery");
                return;
            }
            Print("[CaptureSmoke] The lights drew from the fitted battery and switched off at zero charge.");
            float drift = vector.Distance(m_Mark,m_Target.GetPosition());
            Print("[CaptureSmoke] Released Space and measured settled drift " + drift + "m.");
            if (drift > 0.18 || m_Sled.MTZS_IsCaptureReeling() || m_Sled.MTZS_GetCaptureTarget() != m_Target || m_Sled.MTZS_IsSpringLatchClosed() || m_Sled.MTZS_GetPusher() != m_Operator)
            {
                Finish(false,"released Space did not pause the same capture while keeping the grip");
                return;
            }
            Next(9);
            return;
        }
        if (m_Stage == 9)
        {
            m_Sled.MTZS_SetPushInput(m_Operator,0,0,false,true);
            if (!m_Sled.MTZS_IsCaptureReeling() && elapsed < 0.75)
                return;
            if (!m_Sled.MTZS_IsCaptureReeling())
            {
                Finish(false,"Space could not resume winding from the grip");
                return;
            }
            m_Sled.MTZS_StopPush(m_Operator);
            if (m_Sled.MTZS_IsCaptureReeling() || m_Sled.MTZS_GetCaptureTarget() != m_Target || m_Operator.GetParent() == m_Sled)
            {
                Finish(false,"letting go of the handles did not stop reeling and retain the line");
                return;
            }
            m_Operator.SetPosition(Floor(m_Sled.ModelToWorld("0 0 -1.25")));
            if (!m_Sled.MTZS_StartPush(m_Operator))
            {
                Finish(false,"could not grip again after releasing the handles during winding");
                return;
            }
            Next(4);
            return;
        }
        if (m_Stage == 4)
        {
            m_Sled.MTZS_SetPushInput(m_Operator,0,0,false,true);
            if (m_Sled.MTZS_GetInfected() != m_Target)
            {
                if (elapsed > 16 || (elapsed > 0.75 && !m_Sled.MTZS_IsCaptureReeling()) || m_Sled.MTZS_IsSpringLatchClosed())
                {
                    vector position = m_Sled.WorldToModel(m_Target.GetPosition());
                    Print("[CaptureSmoke] target relative at handoff=" + position);
                    Finish(false,"winch did not hand off to the normal tow hitch");
                }
                return;
            }
            if (m_Sled.MTZS_GetCaptureTarget() || m_Sled.MTZS_IsCaptureReeling() || !m_Sled.MTZS_IsSpringLatchClosed())
            {
                Finish(false,"handoff did not close the latch and expose its release at the crank");
                return;
            }
            Print("[CaptureSmoke] Winch handoff closed the spring latch.");
            Next(8);
            return;
        }
        if (m_Stage == 8)
        {
            m_Sled.MTZS_SetPushInput(m_Operator,0,0,false,true);
            if (!m_Sled.MTZS_IsSpringLatchClosed() || m_Sled.MTZS_GetInfected() != m_Target || !m_Sled.MTZS_FeetOnGround())
            {
                Finish(false,"the latch released or held Space hopped onto the skis at handoff");
                return;
            }
            if (elapsed < 0.75)
                return;
            m_Sled.MTZS_SetPushInput(m_Operator,0,0,false,false);
            Next(10);
            return;
        }
        if (m_Stage == 10)
        {
            m_Sled.MTZS_SetPushInput(m_Operator,0,0,false,true);
            if (!m_Sled.MTZS_IsOnPlatform())
            {
                if (elapsed > 1.5)
                    Finish(false,"a fresh Space after handoff could not hop onto the skis");
                return;
            }
            m_Sled.MTZS_SetPushInput(m_Operator,0,0,false,false);
            Next(11);
            return;
        }
        if (m_Stage == 11)
        {
            m_Sled.MTZS_SetPushInput(m_Operator,0,0,false,false);
            if (!m_Sled.MTZS_FeetOnGround())
            {
                if (elapsed > 1.5)
                    Finish(false,"releasing Space could not hop back down after handoff");
                return;
            }
            m_Sled.MTZS_StopPush(m_Operator);
            m_Operator.SetPosition(Floor(m_Sled.ModelToWorld("0.85 0 -0.75")));
            if (!m_Sled.MTZS_CanReleaseCapture(m_Operator))
            {
                Finish(false,"the closed tow latch did not offer its release at the crank");
                return;
            }
            Print("[CaptureSmoke] Keeping Space held at handoff stayed on the ground. A fresh press hopped onto the skis and release hopped down.");
            m_Operator.SetPosition(Floor(m_Sled.ModelToWorld("-0.90 0 0.15")));
            if (!m_Sled.GetInventory().CreateAttachment("HumanSteakMeat"))
            {
                Finish(false,"vanilla human meat did not fit the bait slot");
                return;
            }
            if (!m_Sled.MTZS_Board(m_Operator))
            {
                Finish(false,"could not board the normal hitch");
                return;
            }
            Next(12);
            return;
        }
        if (m_Stage == 12)
        {
            m_Sled.MTZS_Steer(m_Operator,0,true);
            if (elapsed < 0.35) return;
            if (Math.AbsFloat(m_Sled.MTZS_GetSpeed()) > 0.06)
            {
                if (elapsed > 3) Finish(false,"could not brake to a stationary park");
                return;
            }
            if (m_Sled.MTZS_RequestSeatExit(m_Observer) || !m_Sled.MTZS_RequestSeatExit(m_Operator))
            {
                Finish(false,"park accepted another player or denied the stationary chair rider");
                return;
            }
            m_HandoffOrigin = m_Sled.GetPosition();
            Next(13);
            return;
        }
        if (m_Stage == 13)
        {
            if (m_Sled.MTZS_GetRider() || m_Operator.GetParent() == m_Sled || !m_Sled.MTZS_IsParkingBrakeSet() || !m_Sled.MTZS_IsSpringLatchClosed() || m_Sled.MTZS_GetInfected() != m_Target || m_Target.MTZS_AvailableForTow())
            {
                Finish(false,"parking lost the infected lease, opened the latch, or kept the rider in the chair");
                return;
            }
            // Let the infected's last planted step settle before measuring drift.
            if (elapsed < 0.35) m_Mark = m_Target.GetPosition();
            if (elapsed < 1.55) return;
            float parkedSledTravel = vector.Distance(m_HandoffOrigin,m_Sled.GetPosition());
            float parkedInfectedTravel = vector.Distance(m_Mark,m_Target.GetPosition());
            Print("[CaptureSmoke] With the same infected parked, the sled moved " + parkedSledTravel + "m and the infected moved " + parkedInfectedTravel + "m.");
            if (parkedSledTravel > 0.03 || parkedInfectedTravel > 0.18)
            {
                Finish(false,"the parked sled or its hitched infected drifted");
                return;
            }
            m_Operator.SetPosition(Floor(m_Sled.ModelToWorld("0.85 0 -0.75")));
            if (!m_Sled.MTZS_CanReleaseCapture(m_Operator))
            {
                Finish(false,"the parked spring latch did not offer Open tow latch at the winch");
                return;
            }
            m_Operator.SetPosition(Floor(m_Sled.ModelToWorld("-0.90 0 0.15")));
            if (!m_Sled.MTZS_Board(m_Operator) || m_Sled.MTZS_IsParkingBrakeSet() || m_Sled.MTZS_GetRider() != m_Operator || m_Sled.MTZS_GetInfected() != m_Target || !m_Sled.MTZS_IsSpringLatchClosed())
            {
                Finish(false,"remount did not lift the brake and retain the captured tow");
                return;
            }
            Print("[CaptureSmoke] Park and dismount kept the closed tow available at the winch. Remount lifted the brake.");
            m_HandoffOrigin = m_Sled.GetPosition();
            Next(5);
            return;
        }

        if (m_Stage == 16)
        {
            if (m_Sled.MTZS_GetRider() == m_Operator)
            {
                if (elapsed > 4) Finish(false,"the normal dismount did not brake and park the moving sled");
                return;
            }
            if (m_Operator.GetParent() == m_Sled || !m_Sled.MTZS_IsParkingBrakeSet() || !m_Sled.MTZS_IsSpringLatchClosed() || m_Sled.MTZS_GetInfected() != m_Target)
            {
                Finish(false,"the normal dismount did not retain the latched infected");
                return;
            }
            m_Operator.SetPosition(Floor(m_Sled.ModelToWorld("0.85 0 -0.75")));
            m_Operator.SetDirection(m_Sled.GetDirection());
            bool released = m_Sled.MTZS_ReleaseCapture(m_Operator) && !m_Sled.MTZS_IsSpringLatchClosed() && !m_Sled.MTZS_GetInfected();
            Finish(released && ShotCount(3),"muzzle cradle, miss, early release, grip-only reel, ski handoff, retained tow, remount, sprint, normal dismount and rear latch release");
            return;
        }

        int turn;
        if (elapsed > 2.5 && elapsed < 3.3) turn = 1;
        m_Sled.MTZS_Steer(m_Operator,turn,false,true);
        if (!m_ParkRejectedInMotion && Math.AbsFloat(m_Sled.MTZS_GetSpeed()) > 0.40)
        {
            if (m_Sled.MTZS_ParkAndDismount(m_Operator))
            {
                Finish(false,"park unseated the rider while the sled was moving");
                return;
            }
            m_ParkRejectedInMotion = true;
        }
        DayZInfectedInputController input = m_Target.GetInputController();
        if (input && input.GetMovementSpeed() > 2.9) m_ObservedSprint = true;
        if (m_Sled.MTZS_GetInfected() != m_Target || m_Sled.MTZS_GetRider() != m_Operator || !m_Sled.MTZS_IsSpringLatchClosed())
        {
            Finish(false,"the sprint lost either normal hitch attachment");
            return;
        }
        if (elapsed > 5)
        {
            float sprintDistance = vector.Distance(m_HandoffOrigin,m_Sled.GetPosition());
            Print("[CaptureSmoke] sprint distance=" + sprintDistance + "m from the transferred hitch.");
            if (!m_ObservedSprint || sprintDistance <= 10 || !m_ParkRejectedInMotion || !m_Sled.MTZS_RequestSeatExit(m_Operator))
            {
                Finish(false,"the captured tow did not complete the sprint and accept a normal seat exit");
                return;
            }
            Next(16);
        }
    }

    protected void Finish(bool pass, string result)
    {
        GetGame().GetCallQueue(CALL_CATEGORY_GAMEPLAY).Remove(Tick);
        Print("[CaptureSmoke] Smoke result=" + pass + " " + result);
    }
}

Mission CreateCustomMission(string path)
{
    return new ZedSledCaptureSmoke();
}
