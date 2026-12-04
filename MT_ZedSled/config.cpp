class CfgPatches
{
    class MT_ZedSled
    {
        units[] = {"MT_ZedSled", "MT_ZedSledCapture", "MT_ZedSledAssembly", "MT_ZedSledSkis", "MT_ZedSledPlasticChair", "MT_ZedSledWinch", "MT_ZedSledHarpoon", "MT_ZedSledTiedStick", "MT_ZedSledBaitPole"};
        weapons[] = {};
        requiredVersion = 0.1;
        requiredAddons[] = {"DZ_Data", "DZ_Scripts", "DZ_Gear_Containers", "DZ_Gear_Consumables", "DZ_Gear_Food", "DZ_Gear_Camping", "DZ_Gear_Tools", "DZ_Gear_Crafting", "DZ_Characters_Backpacks", "DZ_Vehicles_Parts", "MT_ShoppingTrolley"};
    };
};

class CfgMods
{
    class MT_ZedSled
    {
        name = "Zed Sled";
        type = "mod";
        dir = "AMTMods/MT_ZedSled";
        inputs = "AMTMods/MT_ZedSled/inputs.xml";
        dependencies[] = {"World", "Mission"};
        class defs
        {
            class imageSets
            {
                files[] = {"AMTMods/MT_ZedSled/data/sled_inventory.imageset"};
            };
            class worldScriptModule
            {
                value = "";
                files[] = {"AMTMods/MT_ZedSled/scripts/4_World"};
            };
            class missionScriptModule
            {
                value = "";
                files[] = {"AMTMods/MT_ZedSled/scripts/5_Mission"};
            };
        };
    };
};

#include "data\sounds\sounds.hpp"

class CfgSlots
{
    class Slot_MT_ZedSledBait
    {
        name = "MT_ZedSledBait";
        displayName = "Bait";
        ghostIcon = "set:mtzs_inventory image:bait";
    };
    class Slot_MT_ZedSledFrontLight
    {
        name = "MT_ZedSledFrontLight";
        displayName = "Front flashlight";
        ghostIcon = "set:mtzs_inventory image:flashlight";
    };
    class Slot_MT_ZedSledDrybag
    {
        name = "MT_ZedSledDrybag";
        displayName = "Drybag";
        ghostIcon = "set:mtzs_inventory image:drybag";
    };
    class Slot_MT_ZedSledToolCase
    {
        name = "MT_ZedSledToolCase";
        displayName = "Tool case";
        ghostIcon = "set:mtzs_inventory image:toolcase";
    };
    class Slot_MT_ZedSledSpareGas
    {
        name = "MT_ZedSledSpareGas";
        displayName = "Spare gas";
        ghostIcon = "set:mtzs_inventory image:sparegas";
    };
    #include "crafting\slots.hpp"
    #include "crafting\bait_slots.hpp"
};

class CfgNonAIVehicles
{
    class ProxyAttachment;

    class Proxymt_zedsled_gas : ProxyAttachment
    {
        scope = 2;
        inventorySlot[] = {"GasCanister"};
        model = "\AMTMods\MT_ZedSled\data\mt_zedsled_gas.p3d";
    };

    class Proxymt_zedsled_battery : ProxyAttachment
    {
        scope = 2;
        inventorySlot[] = {"CarBattery"};
        model = "\AMTMods\MT_ZedSled\data\mt_zedsled_battery.p3d";
    };
    class Proxymt_zedsled_headlight : ProxyAttachment
    {
        scope = 2;
        inventorySlot[] = {"MT_ZedSledFrontLight"};
        model = "\AMTMods\MT_ZedSled\data\mt_zedsled_headlight.p3d";
    };
    class Proxymt_zedsled_drybag : ProxyAttachment
    {
        scope = 2;
        inventorySlot[] = {"MT_ZedSledDrybag"};
        model = "\AMTMods\MT_ZedSled\data\mt_zedsled_drybag.p3d";
    };
    class Proxymt_zedsled_toolcase : ProxyAttachment
    {
        scope = 2;
        inventorySlot[] = {"MT_ZedSledToolCase"};
        model = "\AMTMods\MT_ZedSled\data\mt_zedsled_toolcase.p3d";
    };
    class Proxymt_zedsled_sparegas : ProxyAttachment
    {
        scope = 2;
        inventorySlot[] = {"MT_ZedSledSpareGas"};
        model = "\AMTMods\MT_ZedSled\data\mt_zedsled_sparegas.p3d";
    };
};

class CfgVehicles
{
    class Container_Base;
    class Inventory_Base;
    class Clothing;
    class HouseNoDestruct;
    class Edible_Base;

    class HumanSteakMeat : Edible_Base
    {
        inventorySlot[] += {"MT_ZedSledBait"};
    };
    class Flashlight : Inventory_Base { inventorySlot[] += {"MT_ZedSledFrontLight"}; };
    class DryBag_ColorBase : Clothing { inventorySlot[] += {"MT_ZedSledDrybag"}; };
    class SmallProtectorCase : Container_Base { inventorySlot[] += {"MT_ZedSledToolCase"}; };
    class SmallGasCanister : Inventory_Base { inventorySlot[] += {"MT_ZedSledSpareGas"}; };
    class MediumGasCanister : Inventory_Base { inventorySlot[] += {"MT_ZedSledSpareGas"}; };
    class LargeGasCanister : Inventory_Base { inventorySlot[] += {"MT_ZedSledSpareGas"}; };

    class MT_ZedSled : Container_Base
    {
        scope = 2;
        displayName = "Zed Sled";
        descriptionShort = "A deck chair lashed to two skis. Push by the backrest, hop onto the rear skis to coast, or sit down for an infected tow.";
        model = "\AMTMods\MT_ZedSled\data\zed_sled.p3d";
        // The ski noses and the rider face model +Z.
        reversed = 0;
        animated = 0;
        weight = 9500;
        itemSize[] = {10, 10};
        physLayer = "item_large";
        heavyItem = 1;
        canBeDigged = 0;
        carveNavmesh = 0;
        forceFarBubble = 1;
        attachments[] = {"MT_ZedSledBait", "CarBattery", "Lights", "MT_ZedSledFrontLight", "MT_ZedSledDrybag", "MT_ZedSledToolCase", "MT_ZedSledSpareGas"};
        class GUIInventoryAttachmentsProps
        {
            class Kit
            {
                name = "Sled kit";
                attachmentSlots[] = {"MT_ZedSledBait", "CarBattery", "Lights", "MT_ZedSledFrontLight"};
                icon = "set:dayz_inventory image:cat_common_cargo";
            };
            class Rack
            {
                name = "Salvage rack";
                attachmentSlots[] = {"MT_ZedSledDrybag", "MT_ZedSledToolCase", "MT_ZedSledSpareGas"};
                icon = "set:dayz_inventory image:cat_common_cargo";
            };
        };
        class DamageSystem
        {
            class GlobalHealth
            {
                class Health
                {
                    hitpoints = 200;
                    healthLevels[] = {{1, {}}, {0.7, {}}, {0.5, {}}, {0.3, {}}, {0, {}}};
                };
            };
        };
    };

    class MT_ZedSledCapture : MT_ZedSled
    {
        scope = 2;
        displayName = "Zed Sled (Capture)";
        descriptionShort = "A Zed Sled with a gas-powered capture harpoon and rear hand winch.";
        model = "\AMTMods\MT_ZedSled\data\zed_sled_capture.p3d";
        attachments[] += {"GasCanister"};
        class GUIInventoryAttachmentsProps
        {
            class Kit
            {
                name = "Sled kit";
                attachmentSlots[] = {"MT_ZedSledBait", "CarBattery", "Lights", "MT_ZedSledFrontLight", "GasCanister"};
                icon = "set:dayz_inventory image:cat_common_cargo";
            };
            class Rack
            {
                name = "Salvage rack";
                attachmentSlots[] = {"MT_ZedSledDrybag", "MT_ZedSledToolCase", "MT_ZedSledSpareGas"};
                icon = "set:dayz_inventory image:cat_common_cargo";
            };
        };
    };

    class MT_ZedSledCaptureLeverVisual : HouseNoDestruct
    {
        scope = 1;
        model = "\AMTMods\MT_ZedSled\data\capture_lever.p3d";
    };

    class MT_ZedSledCaptureDrumVisual : HouseNoDestruct
    {
        scope = 1;
        model = "\AMTMods\MT_ZedSled\data\capture_drum.p3d";
    };

    class MT_ZedSledCaptureLatchVisual : HouseNoDestruct
    {
        scope = 1;
        model = "\AMTMods\MT_ZedSled\data\capture_tow_latch.p3d";
    };

    class MT_ZedSledCaptureYokeVisual : HouseNoDestruct
    {
        scope = 1;
        model = "\AMTMods\MT_ZedSled\data\capture_chest_yoke.p3d";
    };
    class MT_ZedSledCaptureWaistEyeVisual : HouseNoDestruct
    {
        scope = 1;
        model = "\AMTMods\MT_ZedSled\data\capture_waist_eye.p3d";
    };
    class MT_ZedSledCaptureCheekLeftVisual : HouseNoDestruct
    {
        scope = 1;
        model = "\AMTMods\MT_ZedSled\data\capture_cheek_left.p3d";
    };
    class MT_ZedSledCaptureCheekRightVisual : HouseNoDestruct
    {
        scope = 1;
        model = "\AMTMods\MT_ZedSled\data\capture_cheek_right.p3d";
    };
    class MT_ZedSledCaptureArmVisual : HouseNoDestruct
    {
        scope = 1;
        model = "\AMTMods\MT_ZedSled\data\capture_tow_arm.p3d";
    };
    class MT_ZedSledCaptureArmEndVisual : HouseNoDestruct
    {
        scope = 1;
        model = "\AMTMods\MT_ZedSled\data\capture_tow_arm_end.p3d";
    };

    class MT_ZedSledChristmasStrandVisual : HouseNoDestruct
    {
        scope = 1;
        model = "\AMTMods\MT_ZedSled\data\sled_xmas_strand.p3d";
        hiddenSelections[] = {"xlights_glass_r", "xlights_glass_g", "xlights_glass_b", "xlights_glass_y"};
        hiddenSelectionsTextures[] =
        {
            "#(argb,8,8,3)color(1,1,1,1,CO)", "#(argb,8,8,3)color(1,1,1,1,CO)",
            "#(argb,8,8,3)color(1,1,1,1,CO)", "#(argb,8,8,3)color(1,1,1,1,CO)"
        };
        hiddenSelectionsMaterials[] =
        {
            "\AMTMods\MT_ShoppingTrolley\data\holiday_red_off.rvmat",
            "\AMTMods\MT_ShoppingTrolley\data\holiday_green_off.rvmat",
            "\AMTMods\MT_ShoppingTrolley\data\holiday_blue_off.rvmat",
            "\AMTMods\MT_ShoppingTrolley\data\holiday_yellow_off.rvmat"
        };
    };

    class MT_ZedSledBaitVisual : HouseNoDestruct
    {
        scope = 1;
        model = "\AMTMods\MT_ZedSled\data\bait_pole.p3d";
    };

    class MT_ZedSledBaitExtensionVisual : HouseNoDestruct
    {
        scope = 1;
        model = "\AMTMods\MT_ZedSled\data\bait_extension.p3d";
    };

    class MT_ZedSledBaitMeatVisual : HouseNoDestruct
    {
        scope = 1;
        model = "\AMTMods\MT_ZedSled\data\bait_meat.p3d";
    };

    class MT_ZedSledTowVisual : HouseNoDestruct
    {
        scope = 1;
        model = "\AMTMods\MT_ZedSled\data\tow_rope.p3d";
    };

    class MT_ZedSledParkingBrakeVisual : HouseNoDestruct
    {
        scope = 1;
        model = "\AMTMods\MT_ZedSled\data\parking_brake.p3d";
    };

    #include "crafting\vehicles.hpp"
    #include "crafting\bait_vehicles.hpp"
};
