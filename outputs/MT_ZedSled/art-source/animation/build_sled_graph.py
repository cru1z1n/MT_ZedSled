"""Merge sled actions into the installed trolley graph without replacing its bindings."""
import argparse
import hashlib
import re
from pathlib import Path

HERE=Path(__file__).resolve().parent
ROOT=HERE.parents[3]
STAGES={"Push":{"In":"push_in","Loop":"push_walk","ActionLoop":"push_jog","Aim":"push_sprint","Action":"ski_hop",
                "Out":"push_out","Out2":"push_out"},
        "Ride":{"In":"chair_in","Loop":"chair_loop","Out":"chair_out","Out2":"chair_out"}}
COMMANDS={"Push":47320,"Ride":47321}
CLIPS="AMTMods/MT_ZedSled/anims/clips"
FIRE = "MT_ZedSledCaptureFire"
REEL = "MT_ZedSledCaptureReel"

def duplicate(src,pattern,rewrite):
    found=list(re.finditer(pattern,src,re.MULTILINE))
    if len(found)!=1:raise ValueError(f"Expected one template match: {pattern}")
    a=found[0]
    return src[:a.end()]+rewrite(a.group(0))+src[a.end():]

def capture_graph(text):
    # Both are full-body commands, but only the fire uses the one-shot table.
    state = r'^      AnimSrcNodeState MT_ZedSledRide \{\n(?:       [^\n]+\n)+      \}\n'
    for name, command in ((FIRE, 47322), (REEL, 47323)):
        text = duplicate(text, state, lambda node: node.replace("MT_ZedSledRide", name).replace("47321", str(command)))

    selector = r'^    AnimSrcNodeGroupSelect InteractOnceErc \{\n(?:     [^\n]+\n)+    \}\n'
    text = duplicate(text, selector, lambda node: node.replace("InteractOnceErc", FIRE))
    selector = r'^    AnimSrcNodeGroupSelect MT_ZedSledRide \{\n(?:     [^\n]+\n)+    \}\n'
    def reel_selector(node):
        node = node.replace("MT_ZedSledRide", REEL)
        return re.sub(r'Child "[^"]+"', f'Child "{REEL}STM"', node)
    text = duplicate(text, selector, reel_selector)

    # Retain the vanilla interruption and remote-state transitions. Our hands
    # reach the crank at the end of In. Starting the loop 0.15s early (the
    # vanilla blend) would pull the hand out of phase with the mechanism.
    machine = r'^    AnimSrcNodeStateMachine ActionContinuous2STM \{\n[\s\S]*?^    \}\n'
    def reel_machine(node):
        node = node.replace("ActionContinuous2STM", REEL + "STM", 1)
        entry = 'FromState "In"\n       ToState "Loop"\n       Duration "0.15"\n       StartTime ""\n       Condition "RemainingTimeLess(0.15)"'
        if node.count(entry) != 1:
            raise ValueError("Native reel entry template changed")
        node = node.replace(entry, entry.replace('Duration "0.15"', 'Duration "0.0"').replace("Less(0.15)", "Less(0.001)"))
        def transition_id(match):
            digest = hashlib.blake2b((REEL + match[1]).encode(), digest_size=8).hexdigest().upper()
            return f'AnimSrcNodeTransition "{{{digest}}}"'
        return re.sub(r'AnimSrcNodeTransition "\{([0-9A-F]+)\}"', transition_id, node)
    return duplicate(text, machine, reel_machine)


def capture_instances(text, clips):
    instances = (
        ("ActionOnce", "InteractOnceErc", FIRE, "Once", "fire"),
        ("ActionContinuous2", "MT_TrolleyRide", REEL, "In", "reel_in"),
        ("ActionContinuous2", "MT_TrolleyRide", REEL, "Loop", "reel_loop"),
        ("ActionContinuous2", "MT_TrolleyRide", REEL, "Out", "reel_out"),
        ("ActionContinuous2", "MT_TrolleyRide", REEL, "Out2", "reel_out"),
    )
    for group, original, name, stage, suffix in instances:
        clip = "mt_zedsled_capture_" + suffix + ".anm"
        meta = (clips / (clip + ".meta")).read_text()
        guid = re.search(r'Name "(\{[0-9A-Fa-f]{16}\})', meta)[1]
        old = f"{group}.{original}.{stage}"
        new = f"{group}.{name}.{stage}"
        pattern = rf'^  AnimSetInstanceSource_Line "{re.escape(old)}" \{{\n   Resource "[^"]+"\n  \}}\n'
        text = duplicate(text, pattern, lambda node: re.sub(r'Resource "[^"]+"', f'Resource "{guid}{CLIPS}/{clip}"', node.replace(old, new)))
    return text


def grip_winch(text, suffix, clips):
    """Sample the crank in its visible phase without leaving the linked push action."""
    if suffix == "player_main.agr":
        variable = r'^   AnimSrcGCTVarFloat MT_TrolleyDeckBlend \{\n(?:    [^\n]+\n)+   \}\n'
        for name in ("MTZS_WinchBlend", "MTZS_WinchPhase", "MTZS_TriggerReach", "MTZS_TriggerPull"):
            text = duplicate(text, variable, lambda block: block.replace("MT_TrolleyDeckBlend", name))
    elif suffix == "player_main.asi":
        template = rf'^  AnimSetInstanceSource_Line "ActionContinuous2\.{REEL}\.Loop" \{{\n   Resource "[^"]+"\n  \}}\n'
        for slot,clip in (("Action","mt_zedsled_grip_winch.anm"),("Aim","mt_zedsled_grip_fire.anm")):
            guid = re.search(r'Name "(\{[A-F0-9]{16}\})', (clips/(clip+".meta")).read_text())[1]
            text = duplicate(text, template, lambda block: re.sub(r'Resource "[^"]+"',
                f'Resource "{guid}{CLIPS}/{clip}"', block.replace(f"{REEL}.Loop", f"{REEL}.{slot}")))
    elif suffix == "Actions.agf":
        template = r'^    AnimSrcNodeIK2Target MT_TrolleyWalkPoseGrips \{\n[\s\S]*?^    \}\n'
        def winch_targets(block):
            return (block.replace("MT_TrolleyWalkPoseGrips", "MTZS_WinchGrips")
                         .replace('Child "MT_TrolleyWalkPose"', 'Child "MTZS_WinchFrame"')
                         .replace("D74F5C060000", "E0B674852199"))
        text = duplicate(text, template, winch_targets)
        text = duplicate(text, template, lambda b: winch_targets(b).replace("Winch","Trigger").replace("E0B674852199","E0B67485219A"))
        marker = '    AnimSrcNodeIK2 MT_TrolleyLockGrips {\n'
        if text.count(marker) != 1:
            raise ValueError("Trolley pre-IK blend point changed")
        nodes = f'''    AnimSrcNodePose MTZS_WinchFrame {{
     EditorPos -41 11
     Source "ActionContinuous2.Action"
     Time "MTZS_WinchPhase"
    }}
    AnimSrcNodeGroupSelect MTZS_WinchSet {{
     EditorPos -39 11
     Child "MTZS_WinchGrips"
     Group "ActionContinuous2"
     Column "{REEL}"
    }}
    AnimSrcNodeBlend MTZS_DriverAtWinch {{
     EditorPos -37 12
     BlendWeight "MTZS_WinchBlend"
     Child0 "MT_TrolleyDriverBlend"
     Child1 "MTZS_WinchSet"
     OptimizeMin 1
     OptimizeMax 1
    }}
    AnimSrcNodePose MTZS_TriggerFrame {{
     EditorPos -41 14
     Source "ActionContinuous2.Aim"
     Time "MTZS_TriggerPull"
    }}
    AnimSrcNodeGroupSelect MTZS_TriggerSet {{
     EditorPos -39 14
     Child "MTZS_TriggerGrips"
     Group "ActionContinuous2"
     Column "{REEL}"
    }}
    AnimSrcNodeBlend MTZS_DriverAtTrigger {{
     EditorPos -37 14
     BlendWeight "MTZS_TriggerReach"
     Child0 "MTZS_DriverAtWinch"
     Child1 "MTZS_TriggerSet"
     OptimizeMin 1
     OptimizeMax 1
    }}
'''
        text = text.replace(marker, nodes+marker)
        text = text.replace(marker+'     EditorPos -36 13\n     Child "MT_TrolleyDriverBlend"',
                            marker+'     EditorPos -36 13\n     Child "MTZS_DriverAtTrigger"')
    return text

def bait_steering(text, suffix, clips):
    if suffix == "player_main.agr":
        variable = r'^   AnimSrcGCTVarFloat MT_TrolleyDeckBlend \{\n(?:    [^\n]+\n)+   \}\n'
        for name, default in (("MTZS_BaitBlend", "0"), ("MTZS_BaitTurn", "0.5")):
            text = duplicate(text, variable, lambda block: re.sub(
                r'DefaultValue [^\n]+', f'DefaultValue {default}', block.replace("MT_TrolleyDeckBlend", name)))
        return text
    if suffix == "player_main.asi":
        for slot, role in (("Action", "seat"), ("Aim", "ski")):
            clip = f"mt_zedsled_bait_{role}.anm"
            guid = re.search(r'Name "(\{[A-F0-9]{16}\})', (clips / (clip + ".meta")).read_text())[1]
            field = f"ActionContinuous2.{REEL}.{slot}"
            template = rf'^  AnimSetInstanceSource_Line "{re.escape(field)}" \{{\n   Resource "[^"]+"\n  \}}\n'
            text = duplicate(text, template, lambda block: re.sub(
                r'Resource "[^"]+"', f'Resource "{guid}{CLIPS}/{clip}"', block.replace(REEL, "MT_ZedSledRide")))
        return text
    if suffix != "Actions.agf":
        return text

    def new_ids(block, label):
        def rename(match):
            guid = hashlib.blake2b((label + match[1]).encode(), digest_size=8).hexdigest().upper()
            return f'"{{{guid}}}"'
        return re.sub(r'"\{([A-F0-9]{16})\}"', rename, block)

    ski_targets = r'^    AnimSrcNodeIK2Target MTZS_WinchGrips \{\n[\s\S]*?^    \}\n'
    text = duplicate(text, ski_targets, lambda block: new_ids(
        block.replace("MTZS_WinchGrips", "MTZS_BaitSkiGrips").replace("MTZS_WinchFrame", "MTZS_BaitSkiFrame"), "SkiBaitGrips"))
    lock = '    AnimSrcNodeIK2 MT_TrolleyLockGrips {\n'
    text = text.replace(lock, '''    AnimSrcNodePose MTZS_BaitSkiFrame {
     EditorPos -41 16
     Source "ActionContinuous2.Aim"
     Time "MTZS_BaitTurn"
    }
    AnimSrcNodeGroupSelect MTZS_BaitSkiSet {
     EditorPos -39 16
     Child "MTZS_BaitSkiGrips"
     Group "ActionContinuous2"
     Column "MT_ZedSledRide"
    }
    AnimSrcNodeBlend MTZS_DriverAtBait {
     EditorPos -37 16
     BlendWeight "MTZS_BaitBlend"
     Child0 "MTZS_DriverAtTrigger"
     Child1 "MTZS_BaitSkiSet"
     OptimizeMin 1
     OptimizeMax 1
    }
    AnimSrcNodePose MTZS_BaitSeatFrame {
     EditorPos -41 19
     Source "ActionContinuous2.Action"
     Time "MTZS_BaitTurn"
    }
    AnimSrcNodeBlend MTZS_BaitSeatLoop {
     EditorPos -37 19
     BlendWeight "MTZS_BaitBlend"
     Child0 "ActionConLoopAnim_1"
     Child1 "MTZS_BaitSeatFrame"
     OptimizeMin 1
     OptimizeMax 0
    }
''' + lock)
    text = text.replace(lock + '     EditorPos -36 13\n     Child "MTZS_DriverAtTrigger"',
                        lock + '     EditorPos -36 13\n     Child "MTZS_DriverAtBait"')

    machine = r'^    AnimSrcNodeStateMachine ActionContinuous2STM \{\n[\s\S]*?^    \}\n'
    text = duplicate(text, machine, lambda block: new_ids(
        block.replace("ActionContinuous2STM", "MTZS_BaitSeatSTM", 1).replace('Child "ActionConLoopAnim_1"', 'Child "MTZS_BaitSeatLoop"'),
        "BaitSeatSTM"))
    for part in ("Pitch", "Roll", "Yaw", "BodyX", "BodyY", "BodyZ"):
        transform = rf'^    AnimSrcNodeProcTransform MT_TrolleySeatAlignDeck{part} \{{\n[\s\S]*?^    \}}\n'
        text = duplicate(text, transform, lambda block: new_ids(
            block.replace("MT_TrolleySeatAlignDeck", "MTZS_BaitSeatAlignDeck").replace('Child "ActionContinuous2STM"', 'Child "MTZS_BaitSeatSTM"'),
            f"BaitSeatAlign{part}"))
    seat = r'(^    AnimSrcNodeGroupSelect MT_ZedSledRide \{\n(?:     [^\n]+\n)+?     Child ")MT_TrolleySeatAlignDeckBodyZ("\n)'
    text, count = re.subn(seat, r'\g<1>MTZS_BaitSeatAlignDeckBodyZ\2', text, flags=re.MULTILINE)
    if count != 1:
        raise ValueError("Could not bind the authored bait pose to the sled chair")
    return text


def build(base,output,clips):
    output.mkdir(exist_ok=True,parents=True)
    for suffix in ("Actions.agf","Master.agf","player_main.agr","player_main.ast","player_main.asi"):
        old=(base/suffix).read_bytes()
        if b'MT_ZedSled' in old:raise ValueError("Overlay already present in input graph")
        new=old.decode("utf-8").replace("\r\n","\n")
        if suffix=="Master.agf":
            (output/suffix).write_bytes(old)
            continue
        if suffix=="player_main.agr":
            (output/suffix).write_text(bait_steering(grip_winch(new,suffix,clips),suffix,clips),encoding="utf-8")
            continue
        for i,(key,stages) in enumerate(STAGES.items()):
            old_name="MT_Trolley"+key;name="MT_ZedSled"+key
            if suffix=="Actions.agf":
                for indent,node in (("      ","State"),("    ","GroupSelect")):
                    pattern=rf'^{indent}AnimSrcNode{node} {old_name} \{{\n(?:{indent} [^\n]+\n)+{indent}\}}\n'
                    new=duplicate(new,pattern,lambda b:b.replace(old_name,name).replace(str(47210+i),str(COMMANDS[key])))
            elif suffix=="player_main.ast":
                pass  # Insert both sorted columns together under ActionContinuous2 below.
            else:
                for stage,anim in stages.items():
                    meta=(clips/f"mt_zedsled_{anim}.anm.meta").read_text()
                    guid=re.search(r'Name "(\{[0-9A-Fa-f]{16}\})',meta)[1]
                    original=f'ActionContinuous2.{old_name}.{stage}'
                    pattern=rf'^  AnimSetInstanceSource_Line "{re.escape(original)}" \{{\n   Resource "[^"]+"\n  \}}\n'
                    resource=f"{guid}{CLIPS}/mt_zedsled_{anim}.anm"
                    new=duplicate(new,pattern,lambda b:re.sub('Resource "[^"]+"',f'Resource "{resource}"',b.replace(old_name,name)))
        if suffix=="player_main.ast":
            marker='    "MT_TrolleyRide"\n'
            assert new.count(marker)==1
            new=new.replace(marker,marker+f'    "{REEL}"\n    "MT_ZedSledPush"\n    "MT_ZedSledRide"\n')
            one_shot='    "LitFlarePne"\n'
            assert new.count(one_shot)==1
            new=new.replace(one_shot,one_shot+f'    "{FIRE}"\n')
        elif suffix=="Actions.agf":
            new=capture_graph(new)
        elif suffix=="player_main.asi":
            new=capture_instances(new,clips)
        (output/suffix).write_text(bait_steering(grip_winch(new,suffix,clips),suffix,clips),encoding="utf-8")

if __name__=="__main__":
    parser=argparse.ArgumentParser()
    parser.add_argument("--base",type=Path,default=ROOT/"MT_ShoppingTrolley/anims/player_main")
    parser.add_argument("--output",type=Path,default=ROOT/"MT_ZedSled/anims/player_main")
    parser.add_argument("--clips",type=Path,default=ROOT/"MT_ZedSled/anims/clips")
    args=parser.parse_args()
    build(args.base,args.output,args.clips)
