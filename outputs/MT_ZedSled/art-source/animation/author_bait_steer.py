"""Solve the right-hand bait grip across a continuous steering sweep."""

import hashlib
from pathlib import Path

import numpy as np

from author_sled import HERE, PUSH_ROOT, SEAT_ROOT, Rig, angles, basis, gait, hop, normalized, seated


CLIPS = HERE.parents[3] / "MT_ZedSled/anims/clips"
SLED_TO_RIG = np.array((-1., 1., 1.))


def bait_pose(rig, on_skis, steer):
    if on_skis:
        pose = hop(rig, 1.)
        grip = np.array((.247, 1.045, -.637)) - PUSH_ROOT
        sweep = .077
    else:
        pose = seated(rig, 1.)
        grip = np.array((.310, .875, .070)) - SEAT_ROOT
        sweep = .091

    grip += (sweep * steer, .014 * abs(steer), -.027 * abs(steer))
    grip *= SLED_TO_RIG
    bones = rig.rest
    wrist_to_knuckle = bones["RightHandMiddle1"][:3, 3] - bones["RightHand"][:3, 3]
    across_palm = bones["RightHandIndex1"][:3, 3] - bones["RightHandPinky1"][:3, 3]
    steering_rotation = angles(0., -17. * steer)
    palm_basis = steering_rotation @ basis(normalized((0., -.34, .94)), np.array((1., 0., 0.)))
    rotation = palm_basis @ basis(wrist_to_knuckle, across_palm).T
    wrist = grip - .68 * (rotation @ wrist_to_knuckle)

    pose.limb("RightArm", "RightForeArm", "RightHand", wrist, np.array((-.72, -.53, -.47)))
    pose.orient("RightHand", rotation @ bones["RightHand"][:3, :3])
    for finger in ("Index", "Middle", "Ring", "Pinky", "Thumb"):
        names = [f"RightHand{finger}{part}" for part in (1, 2, 3)]
        directions = ((.55, -.69, .47), (-.35, -.92, -.14)) if finger == "Thumb" else ((0., -.34, .94), (0., -.94, -.42))
        for bone, child, direction in zip(names, names[1:], directions):
            pose.aim(bone, child, steering_rotation @ normalized(direction))
        if finger != "Thumb":
            pose.turn(names[-1], angles(72.))

    palm = pose.pos("RightHand") + .68 * (pose.pos("RightHandMiddle1") - pose.pos("RightHand"))
    error = np.linalg.norm(palm - grip)
    assert error < .002, (on_skis, steer, error)
    return pose, palm, error


def write_metadata(name):
    original_name = "mt_zedsled_chair_loop"
    template = (CLIPS / f"{original_name}.anm.meta").read_text()
    original_guid = template.split("{")[2].split("}")[0]
    guid = hashlib.sha256(f"MT_ZedSled:{name}".encode()).hexdigest()[:16].upper()
    meta = template.replace(f"{{{original_guid}}}", f"{{{guid}}}").replace(original_name, name)
    (CLIPS / f"{name}.anm.meta").write_text(meta, encoding="ascii")


def main():
    rig = Rig(Path.home() / "Downloads/DayZ_Anim_Pipeline.zip")
    gait.HERE = HERE
    for name, on_skis in (("mt_zedsled_bait_seat", False), ("mt_zedsled_bait_ski", True)):
        poses, palms, errors = zip(*(bait_pose(rig, on_skis, steer) for steer in np.linspace(-1., 1., 31)))
        gait.write_clip(name, rig, poses)
        write_metadata(name)
        sweep = abs(palms[-1][0] - palms[0][0])
        print(f"{name}: palm sweep {sweep * 100:.1f} cm, maximum IK error {max(errors) * 1000:.2f} mm")


if __name__ == "__main__":
    main()
