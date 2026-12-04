// 4_World, server. Steer the hitched infected through its native move command.
modded class ZombieBase
{
	protected const int MTZS_TOW_TIMEOUT_MS = 2000;
	protected const float MTZS_TOW_TURN_RATE = 2.2;
	protected EntityAI m_MTZSTowOwner;
	protected bool m_MTZSTowActive;
	protected int m_MTZSTowUpdatedAt;
	protected float m_MTZSTowHeading;
	protected bool m_MTZSFollowingCourse;
	protected int m_MTZSTowTurnsCorrected;
	protected int m_MTZSNextMoveReset;
	protected int m_MTZSCaptureHitState;
	protected int m_MTZSCaptureHitDeadline;
	protected int m_MTZSCaptureImpactAt;
	protected int m_MTZSCaptureHitsObserved;
	protected const int MTZS_HIT_QUEUED = 1;
	protected const int MTZS_HIT_ISSUED = 2;
	protected const int MTZS_HIT_PLAYING = 3;

	int MTZS_GetTowHeadingRecoveries() { return m_MTZSTowTurnsCorrected; }
	float MTZS_GetTowCourse() { return m_MTZSTowHeading; }
	int MTZS_GetCaptureStaggerCount() { return m_MTZSCaptureHitsObserved; }
	bool MTZS_IsCaptureStaggering() { return m_MTZSCaptureHitState != 0; }
#ifdef DIAG_DEVELOPER
	void MTZS_LogTowState(EntityAI owner)
	{
		bool sameOwner = m_MTZSTowOwner == owner;
		int age = GetGame().GetTime() - m_MTZSTowUpdatedAt;
		Print("[SledHitch] AI active=" + m_MTZSTowActive + " ownerMatches=" + sameOwner + " leaseMs=" + age + " crawl=" + IsCrawling() + " leftLeg=" + GetHealth("LeftLeg","Health") + " rightLeg=" + GetHealth("RightLeg","Health") + " health=" + GetHealth() + " finisher=" + IsBeingBackstabbed());
	}
#endif
	protected float m_MTZSTowSpeed;
	protected bool m_MTZSTowParked;
	protected float m_MTZSParkedHeading;

    bool MTZS_AvailableForTow()
    {
        return MTZS_CanKeepTow() && (!m_MTZSTowActive || !MTZS_HasValidTowLease());
    }

	bool MTZS_BeginTow(EntityAI owner)
	{
		if (!GetGame().IsServer() || !owner || owner.IsSetForDeletion() || !MTZS_CanKeepTow())
			return false;

		if (m_MTZSTowActive)
		{
			if (MTZS_HasValidTowLease())
				return m_MTZSTowOwner == owner;

			MTZS_ClearTow();
		}

		AIAgent agent = GetAIAgent();
		DayZInfectedInputController controller = GetInputController();
		if (!agent || !controller)
			return false;

		m_MTZSTowOwner = owner;
		m_MTZSTowActive = true;
		m_MTZSTowUpdatedAt = GetGame().GetTime();
		m_MTZSTowHeading = GetOrientation()[0] * Math.DEG2RAD;
		m_MTZSFollowingCourse = false;
		m_MTZSTowTurnsCorrected = 0;
		m_MTZSNextMoveReset = 0;
		m_MTZSTowSpeed = DayZInfectedConstantsMovement.MOVEMENTSTATE_IDLE;
		agent.SetKeepInIdle(true);
		return MTZS_SetTowTarget(owner,GetPosition(),0,true);
	}

	// Refresh this target during towing. Speed uses the infected movement modes (0 to 3).
	bool MTZS_SetTowTarget(EntityAI owner, vector target, float speed, bool park = false)
	{
		if (!GetGame().IsServer() || !m_MTZSTowActive || !owner || m_MTZSTowOwner != owner)
			return false;

		if (!MTZS_HasValidTowLease())
		{
			MTZS_ClearTow();
			return false;
		}

		if (park)
		{
			if (!m_MTZSTowParked) m_MTZSParkedHeading = GetOrientation()[0] * Math.DEG2RAD;
			speed = DayZInfectedConstantsMovement.MOVEMENTSTATE_IDLE;
			DayZInfectedInputController controller = GetInputController();
			if (controller)
			{
				if (!m_MTZSTowParked)
				{
					controller.OverrideLookAt(false,vector.Zero);
					controller.OverrideAlertLevel(false,false,0,0);
				}
				controller.OverrideMovementSpeed(true,speed);
				controller.OverrideHeading(true,m_MTZSParkedHeading);
				controller.OverrideTurnSpeed(true,0);
			}
		}
		m_MTZSTowParked = park;
		if (!park)
		{
			vector forward = target - GetPosition();
			if (forward.LengthSq() > 0.001) m_MTZSTowHeading = Math.Atan2(forward[0],forward[2]);
		}
		m_MTZSTowSpeed = Math.Clamp(speed, DayZInfectedConstantsMovement.MOVEMENTSTATE_IDLE, DayZInfectedConstantsMovement.MOVEMENTSTATE_SPRINT);
		m_MTZSTowUpdatedAt = GetGame().GetTime();
		return true;
	}

	void MTZS_EndTow(EntityAI owner)
	{
		if (GetGame().IsServer() && m_MTZSTowActive && owner && m_MTZSTowOwner == owner)
			MTZS_ClearTow();
	}

	bool MTZS_QueueCaptureStagger(MT_ZedSledCapture sled)
	{
		if (!GetGame().IsServer() || !sled || m_MTZSTowOwner != sled || !MTZS_HasValidTowLease() || MTZS_IsCaptureStaggering())
			return false;
		m_MTZSCaptureHitState = MTZS_HIT_QUEUED;
		m_MTZSCaptureImpactAt = GetGame().GetTime() + MT_ZedSledCapture.MTZS_NOSE_TRAVEL_MS + MT_ZedSledCapture.MTZS_WAIST_TRAVEL_MS;
		m_MTZSCaptureHitDeadline = m_MTZSCaptureImpactAt + 1250;
		return true;
	}

	override bool HandleDamageHit(int pCurrentCommandID)
	{
		// The stock handler runs after death, finished commands and crawling.
		// Real incoming hits keep their normal priority and animation throttle.
		if (super.HandleDamageHit(pCurrentCommandID)) return true;
		if (m_MTZSCaptureHitState != MTZS_HIT_QUEUED || !MTZS_HasValidTowLease()) return false;
		if (GetGame().GetTime() < m_MTZSCaptureImpactAt) return false;
		if (pCurrentCommandID != DayZInfectedConstants.COMMANDID_MOVE && pCurrentCommandID != DayZInfectedConstants.COMMANDID_ATTACK) return false;
		m_MTZSCaptureHitState = MTZS_HIT_ISSUED;
		m_MTZSCaptureHitDeadline = GetGame().GetTime() + 1250;
		// Vanilla EvaluateDamageHitAnimation uses type 0 for every heavy body
		// reaction. Starting the same native command does not apply damage.
		StartCommand_Hit(true,0,ComputeHitDirectionAngleEx(m_MTZSTowOwner));
		m_HitElapsedTime = 0;
		return true;
	}

	protected bool MTZS_CanKeepTow()
	{
		return IsAlive() && !IsSetForDeletion() && !IsCrawling() && !IsBeingBackstabbed();
	}

	protected bool MTZS_HasValidTowLease()
	{
		bool isCurrent = GetGame().GetTime() - m_MTZSTowUpdatedAt <= MTZS_TOW_TIMEOUT_MS;
		return isCurrent && m_MTZSTowOwner && !m_MTZSTowOwner.IsSetForDeletion() && MTZS_CanKeepTow();
	}

	protected void MTZS_ClearTow()
	{
		m_MTZSTowActive = false;
		m_MTZSTowParked = false;
		m_MTZSTowOwner = null;
		m_MTZSFollowingCourse = false;
		m_MTZSCaptureHitState = 0;

		DayZInfectedInputController controller = GetInputController();
		if (controller)
		{
			controller.OverrideMovementSpeed(false, 0);
			controller.OverrideHeading(false, 0);
			controller.OverrideTurnSpeed(false, 0);
			controller.OverrideLookAt(false,vector.Zero);
			controller.OverrideAlertLevel(false,false,0,0);
		}

		AIAgent agent = GetAIAgent();
		if (agent && !IsBeingBackstabbed())
			agent.SetKeepInIdle(false);
	}

	override bool ModCommandHandlerBefore(float pDt, int pCurrentCommandID, bool pCurrentCommandFinished)
	{
		if (m_MTZSTowActive)
		{
			if (m_MTZSCaptureHitState != 0)
			{
				if (m_MTZSCaptureHitState == MTZS_HIT_ISSUED && pCurrentCommandID == DayZInfectedConstants.COMMANDID_HIT)
				{
					m_MTZSCaptureHitsObserved++;
					m_MTZSCaptureHitState = MTZS_HIT_PLAYING;
				}
				else if (m_MTZSCaptureHitState == MTZS_HIT_PLAYING)
				{
					if (pCurrentCommandID != DayZInfectedConstants.COMMANDID_HIT) m_MTZSCaptureHitState = 0;
				}
				else if (GetGame().GetTime() >= m_MTZSCaptureHitDeadline)
					m_MTZSCaptureHitState = 0;
			}
			DayZInfectedInputController controller = GetInputController();
			if (!controller || !MTZS_HasValidTowLease())
			{
				MTZS_ClearTow();
			}
			else if (pCurrentCommandID == DayZInfectedConstants.COMMANDID_MOVE)
			{
				float speed = m_MTZSTowSpeed;
				float turnRate = MTZS_TOW_TURN_RATE;
				float heading = m_MTZSTowHeading;
				if (m_MTZSTowParked)
				{
					heading = m_MTZSParkedHeading;
					turnRate = 0;
				}
				else
				{
					// Native sprint locomotion can start a 180-degree root turn even
					// with a steady forward controller heading. Leave its gait and
					// world displacement native and only recover yaw outside the cone.
					float actual = GetOrientation()[0] * Math.DEG2RAD;
					float error = Math.Atan2(Math.Sin(heading - actual),Math.Cos(heading - actual));
					float angle = Math.AbsFloat(error);
					if (angle < 0.35) m_MTZSFollowingCourse = true;
					if (!m_MTZSFollowingCourse && angle > 1.05)
						speed = DayZInfectedConstantsMovement.MOVEMENTSTATE_IDLE;
					else if (m_MTZSFollowingCourse && angle > 0.48)
					{
						DayZInfectedCommandMove move = GetCommand_Move();
						int now = GetGame().GetTime();
						if (move && move.IsTurning() && now >= m_MTZSNextMoveReset)
						{
							move = StartCommand_Move();
							if (move) move.SetStanceVariation(m_StanceVariation);
							m_MTZSNextMoveReset = now + 450;
						}
						float corrected = heading - Math.Clamp(error,-0.25,0.25);
						SetDirection(Vector(Math.Sin(corrected),0,Math.Cos(corrected)));
						m_MTZSTowTurnsCorrected++;
					}
					controller.OverrideLookAt(true,Vector(Math.Sin(heading),0,Math.Cos(heading)));
					controller.OverrideAlertLevel(true,false,0,0);
				}
				controller.OverrideHeading(true, heading);
				controller.OverrideTurnSpeed(true, turnRate);
				controller.OverrideMovementSpeed(true, speed);
			}
		}

		return super.ModCommandHandlerBefore(pDt, pCurrentCommandID, pCurrentCommandFinished);
	}

	override bool FightLogic(int pCurrentCommandID, DayZInfectedInputController pInputController, float pDt)
	{
		if (m_MTZSTowActive)
			return false;

		return super.FightLogic(pCurrentCommandID, pInputController, pDt);
	}

	override bool HandleVault(int pCurrentCommandID, DayZInfectedInputController pInputController, float pDt)
	{
		if (m_MTZSTowActive && pCurrentCommandID != DayZInfectedConstants.COMMANDID_VAULT)
			return false;

		return super.HandleVault(pCurrentCommandID, pInputController, pDt);
	}
}
