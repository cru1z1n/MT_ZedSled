class MT_ZedSledTiedStick : MT_ZedSledPart
{
    scope = 2;
    displayName = "Rope-bound long stick";
    descriptionShort = "The first half of a sled bait pole. Combine it with a second long wooden stick to finish the pole.";
    model = "\AMTMods\MT_ZedSled\data\bait_pole_starter.p3d";
    weight = 950;
    itemSize[] = {1, 8};
    soundImpactType = "wood";
};
class MT_ZedSledBaitPole : MT_ZedSledPart
{
    scope = 2;
    displayName = "Sled bait pole";
    descriptionShort = "Two long wooden sticks bound together with rope. Fit the pole into a crafted Zed Sled's bait pole slot, then add bait to the separate bait slot.";
    model = "\AMTMods\MT_ZedSled\data\bait_pole_kit.p3d";
    weight = 1620;
    itemSize[] = {2, 8};
    inventorySlot[] = {"MT_ZedSledBaitPole"};
    soundImpactType = "wood";
};
