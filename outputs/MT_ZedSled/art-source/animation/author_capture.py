"""Author the ground operator's capture controls on Tommy's survivor rig at 30 fps."""
import hashlib
import math
from pathlib import Path

import numpy as np

from author_sled import HERE, Pose, Rig, SIDES, angles, basis, gait, normalized, smooth


OPERATOR = np.array((.54, 0., -1.075))
BRACE = np.array((.186, .998, -.646))
TRIGGER = np.array((.39, .953, -.677))
LEVER_PIVOT = np.array((.325, .85, -.71))
CRANK_AXIS = np.array((.48, .74, -.68))
KNOB_OFFSET = np.array((0., .08, 0.))
GRIP_OFFSET = np.array((0., .028, -.018))
PALM_PAD = np.array((0., .012, 0.))
CAPTURE = HERE.parents[3] / "MT_ZedSled/anims/clips"
FRAME_COUNTS = {"fire": 30, "reel_in": 15, "reel_loop": 30, "reel_out": 15}


def actor(point):
    # Tommy's FBX has anatomical left on +X; DayZ actor-local left is -X.
    return (np.asarray(point) - OPERATOR) * (-1, 1, 1)


def sled(point):
    return OPERATOR + np.array(point) * (-1, 1, 1)


def control(name, frame):
    span = FRAME_COUNTS[name]
    u = frame / span
    if name == "fire":
        reach = smooth(min(frame / 9, (30 - frame) / 6))
        throw = smooth(min((frame - 9) / 6, (24 - frame) / 6))
        handle = LEVER_PIVOT + angles(-35*throw) @ (TRIGGER - LEVER_PIVOT)
        return reach, 0., throw, handle
    if name == "reel_loop":
        angle = math.tau * u
        return 1., angle, 0., CRANK_AXIS + angles(math.degrees(angle)) @ KNOB_OFFSET
    reach = smooth(u if name == "reel_in" else 1-u)
    return reach, 0., 0., CRANK_AXIS + KNOB_OFFSET


def hand(q, side, sign, knuckle, grip):
    name = side + "Hand"
    rest = q.rig.rest
    middle, index, pinky = (name + finger + "1" for finger in ("Middle","Index","Pinky"))
    palm = rest[middle][:3,3] - rest[name][:3,3]
    across = rest[index][:3,3] - rest[pinky][:3,3]
    axis = normalized(np.array((0., -.38, .925)))
    twist = basis(axis,np.array((-sign,0.,0.))) @ basis(palm,across).T
    q.limb(side+"Arm",side+"ForeArm",name,knuckle-twist@palm,np.array((sign*.62,-.51,-.66)))
    q.orient(name,twist@rest[name][:3,:3])
    for finger in ("Index","Middle","Ring","Pinky","Thumb"):
        bones = [name+finger+str(i) for i in (1,2,3)]
        if finger == "Thumb":
            directions = ((-.55*sign,-.69,.47),(.35*sign,-.92,-.14))
        else:
            directions = ((0.,-.34,.94),(0.,-.94,.34-.76*grip))
        for a,b,direction in zip(bones,bones[1:],directions):
            q.aim(a,b,normalized(np.array(direction)))
        if finger != "Thumb":
            q.turn(bones[-1],angles(30+46*grip))


def pose(rig,name,frame):
    reach, angle, pull, handle = control(name,frame)
    cranking = name != "fire"
    # A low, staggered stance brings the right shoulder over the crank at bottom dead centre.
    q = Pose(rig)
    pelvis = np.array((.542-.034*reach, .914-(.139 if cranking else .079)*reach,
                        -1.034+.074*reach))
    pelvis += np.array((-.004*math.sin(angle), .005*(1-math.cos(angle)), .014*pull))
    q.local["Pelvis"][:3,3]=actor(pelvis)
    q.turn("Pelvis",angles(5+5*reach,3+5*reach))
    q.turn("Spine1",angles(10+8*reach,4+4*reach))
    q.turn("Spine2",angles(6+5*reach,4))
    q.turn("Neck",angles(5+5*reach,3))
    for side,sign in SIDES:
        heel=np.array((.51-.14*sign,.098,-1.075+.075*sign))
        q.limb(side+"UpLeg",side+"Leg",side+"Foot",actor(heel),np.array((sign*.21,.05,1.)))
        q.orient(side+"Foot",angles(0,sign*7)@rig.rest[side+"Foot"][:3,:3])
        if side=="Left":
            rest = np.array((.355,.995,-.873))
            target = BRACE + GRIP_OFFSET
        else:
            rest = np.array((.694,.949,-.903))
            target = handle + GRIP_OFFSET
            if name == "fire":
                length = np.linalg.norm(rig.rest["RightHandMiddle1"][:3,3]-rig.rest["RightHand"][:3,3])
                target = handle + PALM_PAD + .32*length*normalized(np.array((0.,-.38,.925)))
        hand(q, side, sign,actor(rest*(1-reach)+target*reach),reach)
    return q


def main(names=None):
    rig = Rig(Path.home()/"Downloads/DayZ_Anim_Pipeline.zip")
    gait.HERE=HERE
    for name, count in FRAME_COUNTS.items():
        if names and name not in names:
            continue
        poses=[pose(rig,name,f) for f in range(count+1)]
        contacts=[]
        for i,q in enumerate(poses):
            reach,_,_,target=control(name,i)
            if reach == 1:
                for side,center in (("Left",BRACE),("Right",target)):
                    if name=="fire" and side=="Right":
                        wrist=q.pos("RightHand")
                        palm=wrist+.68*(q.pos("RightHandMiddle1")-wrist)
                        error=np.linalg.norm(sled(palm)-PALM_PAD-center)
                    else:
                        error=np.linalg.norm(sled(q.pos(side+"HandMiddle1"))-GRIP_OFFSET-center)
                    contacts.append(error)
            for side,sign in SIDES:
                wanted=np.array((.51-.14*sign,.098,-1.075+.075*sign))
                assert np.linalg.norm(sled(q.pos(side+"Foot"))-wanted)<.0001, (name,i,side)
        assert max(contacts)<.001, (name,max(contacts))
        if name=="reel_loop":
            assert max(np.linalg.norm(poses[0].local[b]-poses[-1].local[b]) for b in rig.order)<1e-7
        clip="mt_zedsled_capture_"+name
        gait.write_clip(clip,rig,poses)
        if name=="fire":
            txa=HERE/(clip+".txa")
            text=txa.read_text().rstrip()
            assert text.endswith("}")
            txa.write_text(text[:-1]+' $events {\n  #event 15 "ActionExec" "" -1\n }\n}\n',encoding="ascii")
        meta=(CAPTURE/"mt_zedsled_ski_hop.anm.meta").read_text()
        guid=hashlib.sha256(("MT_ZedSled:"+clip).encode()).hexdigest()[:16].upper()
        old=meta.split("{")[2].split("}")[0]
        meta=meta.replace("{"+old+"}","{"+guid+"}").replace("mt_zedsled_ski_hop",clip)
        (CAPTURE/(clip+".anm.meta")).write_text(meta,encoding="ascii")
        print(f"{clip}: {count+1} samples, max held knuckle error {1000*max(contacts):.4f} mm",flush=True)


if __name__=="__main__":
    main()
