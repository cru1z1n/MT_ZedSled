"""Author the Zed Sled driver's gait, two-ski hop and deck-chair rider at 30fps."""
from pathlib import Path
from functools import lru_cache
import argparse
import math
import sys

import numpy as np
from scipy.spatial.transform import Rotation
from scipy.interpolate import CubicHermiteSpline

HERE=Path(__file__).resolve().parent
sys.path.insert(0,str(HERE.parents[2]/"MT_ShoppingTrolley/art-source/animation"))
import author_gait as gait
from author_gait import Pose, Rig, SIDES, angles, basis, normalized, smooth

PUSH_ROOT=np.array((0.,0.,-1.015))
MOVING_HANDLE_SETBACK = .080
SEAT_ROOT=np.array((0.,0.,-.08))
# Knuckle bases are slightly above and behind the sled's physical handle.
KNUCKLE=np.array((.186,1.031,-.667))
HOP_FRAMES=18
SKI_SOLE=.057

def arm(q,side,sign,load,knuckle,down=False):
    rig=q.rig
    hand=side+"Hand"
    palm=rig.rest[hand+"Middle1"][:3,3]-rig.rest[hand][:3,3]
    across=rig.rest[hand+"Index1"][:3,3]-rig.rest[hand+"Pinky1"][:3,3]
    want=(np.array((-.52*sign,-.84,.1)),np.array((0.,.12,1.))) if down else (np.array((0.,-.37,.929)),np.array((-sign,0.,0.)))
    twist=basis(*want)@basis(palm,across).T
    wrist=knuckle-twist@palm
    current=q.world[hand].copy()
    q.limb(side+"Arm",side+"ForeArm",hand,current[:3,3]*(1-load)+wrist*load,np.array((sign*.36,-.72,-.55)))
    change=Rotation.from_matrix(twist@rig.rest[hand][:3,:3]@current[:3,:3].T).as_rotvec()
    q.orient(hand,Rotation.from_rotvec(load*change).as_matrix()@current[:3,:3])
    if down:
        for finger in ("Index","Middle","Ring","Pinky","Thumb"):
            f=[hand+finger+str(i) for i in (1,2,3)]
            dirs=((-sign*.51,-.81,.23),(sign*.22,-.93,-.12)) if finger!="Thumb" else ((sign*.22,-.6,.75),(-sign*.49,-.72,-.23))
            for bone,child,d in zip(f,f[1:],dirs):
                orig=normalized(q.pos(child)-q.pos(bone))
                q.aim(bone,child,normalized(orig*(1-load)+np.array(d)*load))
    return np.linalg.norm(q.pos(hand+"Middle1")-knuckle)

def pushing(rig,phase,load,jog=False,sprint=False):
    q=gait.pose(rig,phase,load,jogging=jog,sprinting=False)
    # The taller chair-back bar favors a high hip and flatter shoulders. In
    # faster strides the back leg drives farther while the hands stay pinned.
    if sprint:
        t=phase*math.tau
        q.local["Pelvis"][:3,3]+=(0.,.025+.006*math.cos(t*2),.057)
        q.refresh("Pelvis")
        q.turn("Spine1",angles(11))
        q.turn("Spine2",angles(5))
        q.turn("Neck",angles(-9))
        for side,sign in SIDES:
            u=(phase+(0 if sign==1 else .5))%1
            forward,rise,pitch=gait.footstep(u,jogging=True)
            target=np.array((sign*.13,.104+rise+.013*math.sin(math.pi*u)**2,forward*1.24-.052))
            q.limb(side+"UpLeg",side+"Leg",side+"Foot",target,np.array((sign*.18,.02,1.)))
            q.orient(side+"Foot",angles(pitch)@rig.rest[side+"Foot"][:3,:3])
    for side,sign in SIDES:
        target=KNUCKLE*(sign,1,1)-PUSH_ROOT
        err=arm(q,side,sign,load,target)
        if load==1:assert err<.002,(side,phase,err)
    return q

@lru_cache(maxsize=3)
def drive_swing(stride, contact):
    lead = stride * contact * (.38 if stride > 1.5 else .40)
    trail = lead - stride * contact
    reach = stride * (1 - contact)
    # Finish the backswing early and limit the forward reach before
    # planting. Both contacts match the linear speed of the moving sled.
    swing = CubicHermiteSpline(
        [0., .12, .48, .86, 1.],
        [trail, trail - .030, (trail + lead) * .5, lead + .029, lead],
        [-reach, 0., 1.9 * stride * contact, 0., -reach])
    return swing

def drive_foot(phase, stride, contact, center_z, clearance, heel_pitch):
    # The toe of the reference boot travels backwards in body space by the same
    # distance the sled moves forwards. Roll the heel over it at toe-off.
    lead = stride * contact * (.38 if stride > 1.5 else .40)
    toe = .209
    height = 0.
    if phase <= contact:
        forward = lead - stride * phase
        pitch = heel_pitch * smooth((phase / contact - .65) / .35)
    else:
        u = (phase - contact) / (1 - contact)
        forward = float(drive_swing(stride, contact)(u))
        height = clearance * math.sin(math.pi * u) ** 1.6
        pitch = heel_pitch * (1 - smooth(u / .55))
        pitch -= 7 * math.sin(math.pi * max(0., (u - .42) / .58)) ** 2
    rotation = angles(pitch)
    support = np.array((0., height, center_z + toe + forward))
    ankle = support - rotation @ np.array((0., -.115, toe))
    return ankle, rotation

def moving_push(rig, phase, jog=False, sprint=False):
    q = pushing(rig, phase, 1, jog, sprint)
    height, bob, stride, contact, clearance, pitch = .973, .0015, 1.02, .515, .075, 14
    if jog:
        height, bob, stride, contact, clearance, pitch = .953, .003, 1.68, .376, .125, 16
    if sprint:
        height, bob, stride, contact, clearance, pitch = .957, .003, 2.0832, .305, .160, 20

    a = math.tau * phase
    center_z = (.096 if sprint else .039 if jog else .020) + .020 - MOVING_HANDLE_SETBACK
    q.local["Pelvis"][1, 3] = height - bob * math.cos(2 * a + .3)
    q.local["Pelvis"][2, 3] += .020 + .025 * math.cos(2 * a) - MOVING_HANDLE_SETBACK
    if jog:
        q.local["Pelvis"][2, 3] += (.005 if sprint else .014) * math.sin(2 * a + .55)
    if sprint:
        q.local["Pelvis"][2, 3] += .004 * math.cos(4 * a)
    q.refresh("Pelvis")
    if jog and not sprint:
        q.turn("Spine1", angles(-4))

    for side, sign in SIDES:
        u = (phase + (0 if sign == 1 else .5)) % 1
        ankle, rotation = drive_foot(u, stride, contact, center_z, clearance, pitch)
        ankle[0] = sign * (.125 if sprint else .115)
        q.limb(side + "UpLeg", side + "Leg", side + "Foot", ankle, np.array((sign * .13, 0., 1.)))
        q.orient(side + "Foot", rotation @ rig.rest[side + "Foot"][:3, :3])
        error = np.linalg.norm(q.pos(side + "Foot") - ankle)
        if error > .0005: raise AssertionError((side, phase, "foot", error))
        error = arm(q, side, sign, 1, KNUCKLE * (sign, 1, 1) - PUSH_ROOT)
        assert error < .002, (side, phase, "handle", error)
    return q

def hop(rig,u):
    q=pushing(rig,0,1)
    flight=min(u/.83,1)
    arc=4*flight*(1-flight)
    slide=smooth(min(1,flight))
    cushion=max(0.,1-abs(u-.84)/.16)
    q.local["Pelvis"][:3,3]+=(0.,.065*arc+.027*slide-.030*cushion,.080*slide)
    q.refresh("Pelvis");q.turn("Spine1",angles(7*arc+3*slide))
    q.turn("Neck",angles(-4*arc))
    for side,sign in SIDES:
        ground=np.array((sign*.121,.101,-.055-.030*sign))
        land=np.array((sign*.257,SKI_SOLE+.098,-.787-.007*sign))-PUSH_ROOT
        ankle=ground*(1-slide)+land*slide
        ankle[1]+=.184*arc
        q.limb(side+"UpLeg",side+"Leg",side+"Foot",ankle,np.array((sign*.31,.08,1.)))
        q.orient(side+"Foot",angles(-10*arc)@rig.rest[side+"Foot"][:3,:3])
        assert arm(q,side,sign,1,KNUCKLE*(sign,1,1)-PUSH_ROOT)<.002
        if u==1:assert np.linalg.norm(q.pos(side+"Foot")-land)<.001
    return q

def seated(rig,u,breath=0):
    q=Pose(rig)
    sit=smooth(u);air=math.sin(math.pi*u)**2
    # Finish the existing side entry before settling against the slatted back.
    settle=smooth((u-.50)/.50)
    start=np.array((.53,1.015,-.17))-SEAT_ROOT
    rest=np.array((0.,.605,-.239))-SEAT_ROOT
    q.local["Pelvis"][:3,3]=start*(1-sit)+rest*sit
    q.local["Pelvis"][:3,3]+=np.array((0.,.075,-.031))*settle
    q.local["Pelvis"][1,3]+=.07*air+.0015*breath*sit
    q.turn("Pelvis",angles(-9*sit-13*settle,8*air,-4*air))
    q.turn("Spine1",angles((-6+.65*breath)*sit-7*settle))
    q.turn("Spine2",angles(2*sit+2*settle))
    q.turn("Neck",angles(10*sit+settle))
    for side,sign in SIDES:
        lift=smooth(np.clip((u-(.004 if sign<0 else .24))/(.75 if sign<0 else .76),0,1))
        a=np.array((.53+sign*.103,.098,-.17-.025*sign))-SEAT_ROOT
        b=np.array((sign*.257,.153,.225+.04*sign))-SEAT_ROOT
        # The left heel tucks beside the folded tow arm. The other boot
        # extends onto the forward runner past the chair's front support.
        resting_foot=(.210,.158,.220) if side=="Left" else (-.304,.201,.385)
        b+=(np.array(resting_foot)-SEAT_ROOT-b)*settle
        foot=a*(1-lift)+b*lift
        foot[1]+=(.40 if sign<0 else .28)*math.sin(math.pi*lift)**1.5
        q.limb(side+"UpLeg",side+"Leg",side+"Foot",foot,np.array((sign*(.17+.13*settle),.76,.74)))
        pitch=-8*settle if side=="Left" else 0.
        q.orient(side+"Foot",angles(pitch,sign*(3*sit+settle))@rig.rest[side+"Foot"][:3,:3])
        target=np.array((sign*.295,.716,-.199-.014*sign))-SEAT_ROOT
        arm(q,side,sign,sit,target,True)
        if settle:
            rest_seated_hand(q,side,sign,settle)
    return q

def rest_seated_hand(pose,side,sign,weight):
    # Lay the forearm along the moulded armrest, with a relaxed wrist and
    # fingers resting towards its nose. The climb keeps its original grip.
    hand=side+"Hand"
    middle=hand+"Middle1"
    rest=pose.rig.rest
    palm=rest[middle][:3,3]-rest[hand][:3,3]
    across=rest[hand+"Index1"][:3,3]-rest[hand+"Pinky1"][:3,3]
    rotation=basis(np.array((sign*.17,-.30,.94)),(-sign,0,0))@basis(palm,across).T
    knuckle=np.array((sign*.313,.725,-.085-.021*sign))-SEAT_ROOT
    old=pose.world[hand].copy()
    wrist=(1-weight)*old[:3,3]+weight*(knuckle-rotation@palm)
    old_pole=normalized(pose.pos(side+"ForeArm")-pose.pos(side+"Arm"))
    pole=(1-weight)*old_pole+weight*np.array((sign*.32,-.90,.08))
    pose.limb(side+"Arm",side+"ForeArm",hand,wrist,pole)
    change=Rotation.from_matrix(rotation@rest[hand][:3,:3]@old[:3,:3].T).as_rotvec()
    pose.orient(hand,Rotation.from_rotvec(weight*change).as_matrix()@old[:3,:3])
    for finger,splay in zip(("Index","Middle","Ring","Pinky","Thumb"),(-.06,-.02,.06,.13,-.4)):
        bones=[hand+finger+str(i) for i in (1,2,3)]
        directions=((sign*splay,-.12,.99),(sign*splay,-.37,.84))
        if finger=="Thumb":
            directions=((-sign*.60,-.37,.53),(-sign*.32,-.52,.58))
        for bone,child,direction in zip(bones,bones[1:],directions):
            old_direction=normalized(pose.pos(child)-pose.pos(bone))
            pose.aim(bone,child,normalized((1-weight)*old_direction+weight*np.array(direction)))
    if weight==1:
        assert np.linalg.norm(pose.pos(middle)-knuckle)<.001

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--gaits-only", action="store_true", help="export just the three moving push loops")
    options = parser.parse_args()
    rig=Rig(Path.home()/"Downloads/DayZ_Anim_Pipeline.zip")
    gait.HERE=HERE
    clips={"push_walk":[moving_push(rig,i/34) for i in range(35)],
           "push_jog":[moving_push(rig,i/24,True) for i in range(25)],
           "push_sprint":[moving_push(rig,i/24,True,True) for i in range(25)]}
    if not options.gaits_only:
        take=[pushing(rig,0,smooth(i/12)) for i in range(13)]
        chair=[seated(rig,i/32) for i in range(33)]
        clips.update({"push_in":take,"push_out":take[::-1],
                      "ski_hop":[hop(rig,i/HOP_FRAMES) for i in range(HOP_FRAMES+1)],
                      "chair_in":chair,"chair_out":chair[::-1],
                      "chair_loop":[seated(rig,1,math.sin(math.tau*i/75)) for i in range(76)]})
    for name,frames in clips.items():
        if name.endswith(("walk","jog","sprint","loop")):
            assert max(np.linalg.norm(frames[0].local[b]-frames[-1].local[b]) for b in rig.order)<1e-6
        gait.write_clip("mt_zedsled_"+name,rig,frames)
        print(name, len(frames),flush=True)

if __name__=="__main__":main()
