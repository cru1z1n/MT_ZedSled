"""Two-bone arm solution for the rear driver's moving capture lever."""
import hashlib
import re
from pathlib import Path

import numpy as np

from author_capture import LEVER_PIVOT, TRIGGER, hand
from author_grip_winch import AXES, CLIPS
from author_sled import HERE, KNUCKLE, PUSH_ROOT, Rig, angles, arm, gait, normalized, pushing

NAME = "mt_zedsled_grip_fire"


def held_pose(rig, phase):
    pose = pushing(rig, .03, 1)
    # Use the planted rear-handle stance for the short pull. Both contacts
    # are solved in the linked driver's coordinate frame.
    pose.turn("Spine1", angles(5, -4, 6))
    pose.turn("Spine2", angles(4, -3, 4))
    left_error = arm(pose, "Left", 1, 1, KNUCKLE-PUSH_ROOT)
    knob = LEVER_PIVOT + angles(-35*phase) @ (TRIGGER-LEVER_PIVOT)
    palm_target = AXES*(knob-PUSH_ROOT) + (0.,.012,0.)
    palm_dir = normalized(np.array((0.,-.38,.925)))
    length = np.linalg.norm(rig.rest["RightHandMiddle1"][:3,3] - rig.rest["RightHand"][:3,3])
    hand(pose,"Right",-1,palm_target+.32*length*palm_dir,1)
    wrist = pose.pos("RightHand")
    palm = wrist + .68*(pose.pos("RightHandMiddle1")-wrist)
    return pose, left_error, np.linalg.norm(palm-palm_target)


if __name__ == "__main__":
    rig = Rig(Path.home()/"Downloads/DayZ_Anim_Pipeline.zip")
    frames = [held_pose(rig, n/15) for n in range(16)]
    left = max(f[1] for f in frames)
    right = max(f[2] for f in frames)
    print(f"Left knuckle {left*1000:.3f} mm, right palm {right*1000:.3f} mm")
    assert max(left,right)<.001
    gait.HERE = HERE
    gait.write_clip(NAME,rig,[row[0] for row in frames])
    template = (CLIPS/"mt_zedsled_grip_winch.anm.meta").read_text()
    guid = hashlib.sha256(("MT_ZedSled:"+NAME).encode()).hexdigest()[:16].upper()
    meta = re.sub(r'\{[0-9A-F]{16}\}',"{"+guid+"}",template,count=1)
    (CLIPS/(NAME+".anm.meta")).write_text(meta.replace("mt_zedsled_grip_winch",NAME),encoding="ascii")
