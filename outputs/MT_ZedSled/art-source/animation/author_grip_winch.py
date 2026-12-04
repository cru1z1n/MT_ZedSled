"""Rear-handle winching pose. Phase zero is the top of the physical crank."""

from pathlib import Path
import hashlib
import math

import numpy as np

from author_capture import CRANK_AXIS, KNOB_OFFSET, hand
from author_sled import HERE, KNUCKLE, PUSH_ROOT, Rig, SIDES, angles, gait, normalized, pushing


NAME = "mt_zedsled_grip_winch"
CLIPS = HERE.parents[3] / "MT_ZedSled/anims/clips"
AXES = np.array((-1., 1., 1.))


def grip_winch(rig, phase):
    turn = math.tau * phase
    knob = CRANK_AXIS + angles(math.degrees(turn)) @ KNOB_OFFSET
    pose = pushing(rig, .03, 1)
    brace_wrist = pose.pos("LeftHand")
    brace_rotation = pose.world["LeftHand"][:3,:3].copy()
    ankles = {side: pose.pos(side+"Foot").copy() for side, _ in SIDES}
    foot_bases = {side: pose.world[side+"Foot"][:3,:3].copy() for side, _ in SIDES}
    # Stay centred over the two planted feet while the torso shifts into the
    # right shoulder to cover the bottom of the knob's circle without stretching.
    pose.local["Pelvis"][:3,3] = (-.108, .800+.009*math.cos(turn), .067)
    pose.refresh("Pelvis")
    pose.turn("Spine1", angles(14, -5, 9))
    pose.turn("Spine2", angles(9, -7, 7))
    pose.turn("Neck", angles(-6, 9, -5))
    for side, sign in SIDES:
        target = ankles[side]
        pose.limb(side+"UpLeg", side+"Leg", side+"Foot", target, np.array((sign*.26,.08,1.)))
        pose.orient(side+"Foot", foot_bases[side])
        assert np.linalg.norm(pose.pos(side+"Foot")-target)<.0002
    # The cranking lean carries the left shoulder inboard. Fold the elbow
    # back and out beside the ribs while the supporting palm stays on the bar.
    pose.limb("LeftArm", "LeftForeArm", "LeftHand", brace_wrist, np.array((.85, -.45, -.50)))
    pose.orient("LeftHand", brace_rotation)
    left_error = np.linalg.norm(pose.pos("LeftHandMiddle1")-(KNUCKLE-PUSH_ROOT))
    # 68% from wrist to Middle1 is the same palm landmark sampled in the game.
    # Curl the fingers around the free end of the horizontal rubber grip.
    rs = rig.rest
    palm_length = np.linalg.norm(rs["RightHandMiddle1"][:3,3]-rs["RightHand"][:3,3])
    palm_direction = normalized(np.array((0., -.38, .925)))
    palm_target = AXES*(knob-PUSH_ROOT) + (0.,.012,0.)
    middle = palm_target + .32*palm_length*palm_direction
    hand(pose,"Right",-1,middle,1.)
    wrist = pose.pos("RightHand")
    palm = wrist + .68*(pose.pos("RightHandMiddle1")-wrist)
    return pose, left_error, np.linalg.norm(palm-palm_target)


def main():
    rig = Rig(Path.home()/"Downloads/DayZ_Anim_Pipeline.zip")
    frames = [grip_winch(rig, i/30) for i in range(31)]
    left, right = [max(f[k] for f in frames) for k in (1,2)]
    print(f"Closed-curve IK maximum error: left grip {left*1000:.3f} mm, right palm {right*1000:.3f} mm")
    assert max(left,right)<.001
    poses = [f[0] for f in frames]
    assert max(np.linalg.norm(poses[0].local[b]-poses[-1].local[b]) for b in rig.order)<1.e-6
    gait.HERE=HERE
    gait.write_clip(NAME,rig,poses)
    template=(CLIPS/"mt_zedsled_capture_reel_loop.anm.meta").read_text()
    guid=hashlib.sha256(("MT_ZedSled:"+NAME).encode()).hexdigest()[:16].upper()
    original=template.split("{")[2].split("}")[0]
    meta=template.replace("{"+original+"}","{"+guid+"}").replace("mt_zedsled_capture_reel_loop",NAME)
    (CLIPS/(NAME+".anm.meta")).write_text(meta,encoding="ascii")


if __name__=="__main__":
    main()
