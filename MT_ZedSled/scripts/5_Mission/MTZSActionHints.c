modded class ActionTargetsCursor
{
    protected bool m_MTZS_HintVisible;
    protected bool m_MTZS_HintWasLatch;
    protected bool m_MTZS_HintNeedsUpdate;
    protected const ref array<typename> MTZS_HintObstructions = { PPERequester_BurlapSackEffects, PPERequester_FlashbangEffects };

    override void Update(bool fullUpdate = true)
    {
        PlayerBase owner = PlayerBase.Cast(GetGame().GetPlayer());
        if (!MTZS_CanShowHint(owner))
        {
            if (m_MTZS_HintVisible)
            {
                m_MTZS_HintVisible = false;
                SetControllerIcon("interact", "UAAction");
                SetControllerIcon("continuous_interact", "UAAction");
                super.OnInputDeviceChanged(GetGame().GetInput().GetCurrentInputDevice());
                HideRootWidget();
                fullUpdate = true;
            }
            super.Update(fullUpdate);
            return;
        }

        if (!m_MTZS_HintVisible)
        {
            super.Update(true);
            if (m_Root.IsVisible()) return;
            // Stock construction panels also have to be hidden before their first use.
            foreach (int category, array<ref TargetActionInfoPanelBase> panels : m_TargetActionInfoPanelMap)
            {
                foreach (TargetActionInfoPanelBase panel : panels)
                    panel.PerformPanelCleanup();
            }
            m_ActiveInfoPanels.Clear();
            m_CachedObject.Invalidate();
        }

        bool latch = owner.MTZS_IsLatchActionHint();
        if (!m_MTZS_HintVisible || m_MTZS_HintWasLatch != latch || m_MTZS_HintNeedsUpdate)
        {
            m_Root.FindAnyWidget("item").Show(false);
            m_Root.FindAnyWidget("single").Show(false);
            m_Root.FindAnyWidget("continuous").Show(false);
            if (latch)
            {
                m_Root.FindAnyWidget("interact").Show(false);
                MTZS_ShowHintRow(owner, "continuous_interact", "Release, then hold to ski", "UAGetOver");
            }
            else
            {
                m_Root.FindAnyWidget("continuous_interact").Show(false);
                MTZS_ShowHintRow(owner, "interact", "Park and get out", "UAAction");
            }
            m_MTZS_HintWasLatch = latch;
            m_MTZS_HintNeedsUpdate = false;
        }

        m_MTZS_HintVisible = true;
        BuildFixedCursor(false);
        m_Root.Show(true);
    }

    override protected void OnInputPresetChanged()
    {
        super.OnInputPresetChanged();
        m_MTZS_HintNeedsUpdate = true;
    }

    override protected void OnInputDeviceChanged(EInputDeviceType pInputDeviceType)
    {
        super.OnInputDeviceChanged(pInputDeviceType);
        m_MTZS_HintNeedsUpdate = true;
    }

    protected bool MTZS_CanShowHint(PlayerBase owner)
    {
        if (!m_Root || !m_Hud || !owner || !owner.MTZS_GetActionHintSled() || !owner.GetActionManager()) return false;
        ActionBase running = owner.GetActionManager().GetRunningAction();
        if (owner.MTZS_IsLatchActionHint())
        {
            if (!ActionMTZS_Push.Cast(running)) return false;
        }
        else if (!ActionMTZS_Board.Cast(running)) return false;

        if (m_Hud.GetHudVisibility().IsContextFlagActive(IngameHudVisibility.HUD_HIDE_FLAGS | EHudContextFlags.INVENTORY_OPEN)) return false;
        return !PPEManagerStatic.GetPPEManager().IsAnyRequesterRunning(MTZS_HintObstructions);
    }

    protected void MTZS_ShowHintRow(PlayerBase owner, string row, string caption, string input)
    {
        Widget actionRow = m_Root.FindAnyWidget(row);
        TextWidget label = TextWidget.Cast(actionRow.FindAnyWidget(row + "_action_name"));
        Widget keycap = actionRow.FindAnyWidget(row + "_btn_icon");
        TextWidget keyText = TextWidget.Cast(actionRow.FindAnyWidget(row + "_btn_text"));
        RichTextWidget padIcon = RichTextWidget.Cast(actionRow.FindAnyWidget(row + "_btn_icon_xbox"));
        string controllerGlyph;
        if (GetGame().GetInput().GetCurrentInputDevice() == EInputDeviceType.CONTROLLER)
            controllerGlyph = InputUtils.GetRichtextButtonIconFromInputAction(input, "", EUAINPUT_DEVICE_CONTROLLER);

        string binding = owner.MTZS_HintBinding(input, "Unbound");
        keyText.SetText(binding);
        int keyWidth, keyHeight;
        keyText.GetTextSize(keyWidth, keyHeight);
        float capWidth, capHeight;
        keyText.GetScreenSize(capWidth, capHeight);
        bool useKeycap = controllerGlyph == "" && capWidth > 0 && keyWidth <= capWidth;
        // The stock keycap clips long key names and modifier chords.
        if (!useKeycap && controllerGlyph == "") caption = "[" + binding + "]  " + caption;

        label.SetText(caption);
        keycap.SetAlpha(1.0);
        keycap.Show(useKeycap);
        keyText.Show(true);
        actionRow.FindAnyWidget(row + "_btn_inner_icon").Show(false);
        padIcon.SetAlpha(1.0);
        padIcon.SetText(controllerGlyph);
        padIcon.Show(controllerGlyph != "");
        actionRow.FindAnyWidget(row + "_mlt_wrapper").Show(false);
        actionRow.FindAnyWidget(row + "_mlt_wrapper_not_select").Show(false);
        actionRow.Show(true);
    }
};
