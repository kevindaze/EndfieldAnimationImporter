"""Smoke-test the standalone Windows importer with generated humanoid motion."""
import json
import math
import struct
import subprocess
import sys
import tempfile
from pathlib import Path

BONES = [
    ("Pelvis", "Hips", None, (0, 1, 0)),
    ("Spine", "Spine", "Pelvis", (0, 1.2, 0)),
    ("Neck", "Neck", "Spine", (0, 1.5, 0)),
    ("Head", "Head", "Neck", (0, 1.65, 0)),
]
for side, prefix, sign in [("L", "Left", 1), ("R", "Right", -1)]:
    BONES.extend([
        (side+"_UpperArm", prefix+"Arm", "Spine", (.22*sign, 1.42, 0)),
        (side+"_Forearm", prefix+"ForeArm", side+"_UpperArm", (.38*sign, 1.34, 0)),
        (side+"_Hand", prefix+"Hand", side+"_Forearm", (.55*sign, 1.25, 0)),
        (side+"_Thigh", prefix+"UpLeg", "Pelvis", (.12*sign, 1.0, 0)),
        (side+"_Calf", prefix+"Leg", side+"_Thigh", (.12*sign, .55, -.015)),
        (side+"_Foot", prefix+"Foot", side+"_Calf", (.12*sign, .12, 0)),
    ])


def matrix(x=0, y=0, z=0):
    return [[1,0,0,x], [0,1,0,y], [0,0,1,z], [0,0,0,1]]


def reference():
    bones, palette = [], []
    for name, _, parent, p in BONES:
        record = {"name":"Bip001_"+name, "key":name}
        bones.append(dict(record, actor=1, parent_key=parent, world_matrix=matrix(*p),
                          world_position=p, world_rotation_xyzw=(0,0,0,1)))
        palette.append(dict(record, inverse_bind_matrix=matrix(*(-v for v in p))))
    return {"format":"endfield-skeleton-pose-reference", "version":1,
            "partner":"chr_test", "bones":bones,
            "mesh_bindposes":[{"actor":1, "root_world_to_local":matrix(),
                               "renderer_local_to_world":matrix(), "bones":palette}]}


def vmd(ik=False, squat=False, zero_quat=False, trailing_padding=0):
    def name(s,size):
        return s.encode("cp932").ljust(size,b"\0")

    def bone(s,frame,position,rotation):
        curve=bytes([20]*8+[107]*8)+bytes(48)
        return name(s,15)+struct.pack("<I7f",frame,*position,*rotation)+curve

    entries = [bone("センター",0,(0,0,0),(0,0,0,0) if zero_quat else (0,0,0,1)),
               bone("センター",30,(0,-3,0) if squat else (2,1,1),(0,0,0,1)),
               bone("上半身",0,(0,0,0),(0,0,0,1)),
               bone("上半身",30,(0,0,0),(0,0,math.sin(.2),math.cos(.2)))]
    if ik:
        for frame, offset in [(0,(3,10,-6)),(30,(1,7,-7))]:
            entries.append(bone("左足ＩＫ",frame,offset,(0,0,0,1)))
            entries.append(bone("左つま先ＩＫ",frame,(.1,-.4,.2),(0,0,0,1)))
    return name("Vocaloid Motion Data 0002",30)+name("fixture",20)+struct.pack("<I",len(entries))+b"".join(entries)+bytes(20+trailing_padding)


def fbx(sibling_spine=False):
    ids={name:100+i for i,(name,_,_,_) in enumerate(BONES)}
    positions={name:p for name,_,_,p in BONES}
    models, connections = [], []
    if sibling_spine:
        models.append('''Model: 99, "Model::ArmatureRoot", "Null" {
            Version: 232
            Properties70: { P: "Lcl Translation", "Lcl Translation", "", "A",0,0,0 }
        }''')
        connections.append('C: "OO",99,0')
    for name, source, parent, point in BONES:
        if sibling_spine and name in ("Pelvis", "Spine"):
            parent_id = 99
            parent_point = (0, 0, 0)
        else:
            parent_id = ids.get(parent, 0)
            parent_point = positions.get(parent, (0, 0, 0))
        x,y,z=(100*(a-b) for a,b in zip(point,parent_point))
        models.append(f'''Model: {ids[name]}, "Model::{source}", "LimbNode" {{
            Version: 232
            Properties70: {{ P: "Lcl Translation", "Lcl Translation", "", "A",{x},{y},{z} }}
        }}''')
        connections.append(f'C: "OO",{ids[name]},{parent_id}')
    fragment='''AnimationStack: 500, "AnimStack::Fixture", "" {
        Properties70: {
            P: "LocalStart", "KTime", "Time", "",0
            P: "LocalStop", "KTime", "Time", "",46186158000
            P: "ReferenceStart", "KTime", "Time", "",0
            P: "ReferenceStop", "KTime", "Time", "",46186158000
        }
    }
    AnimationLayer: 501, "AnimLayer::BaseLayer", "" {}
    AnimationCurveNode: 502, "AnimCurveNode::T", "" {
        Properties70: {
            P: "d|X", "Number", "", "A",0
            P: "d|Y", "Number", "", "A",100
            P: "d|Z", "Number", "", "A",0
        }
    }
    AnimationCurve: 503, "AnimCurve::", "" {
        Default: 0
        KeyVer: 4008
        KeyTime: *2 { a: 0,46186158000 }
        KeyValueFloat: *2 { a: 0,40 }
        KeyAttrFlags: *1 { a: 4 }
        KeyAttrDataFloat: *4 { a: 0,0,0,0 }
        KeyAttrRefCount: *1 { a: 2 }
    }'''
    links='''C: "OO",501,500
    C: "OO",502,501
    C: "OP",502,100,"Lcl Translation"
    C: "OP",503,502,"d|X"'''
    return ('; FBX 7.4.0 project file\nFBXHeaderExtension: { FBXHeaderVersion: 1003\n FBXVersion: 7400 }\n'
            'Objects: {\n'+'\n'.join(models)+'\n'+fragment+'\n}\nConnections: {\n'+'\n'.join(connections)+'\n'+links+'\n}\n').encode()


def invoke(worker, root, name, data, accept=True):
    source=root/name
    source.write_bytes(data)
    destination=root/(source.stem+"-output")
    destination.mkdir()
    run=subprocess.run([str(worker),str(source),str(destination),"--reference",str(root/"reference.json"),
                        "--actor","partner"],capture_output=True,timeout=20)
    result=json.loads((destination/"result.json").read_bytes())
    assert result["ok"]==accept and (run.returncode==0)==accept, result
    if accept:
        assert len(result["files"])==1
        clip=json.loads((destination/result["files"][0]).read_bytes())
        assert clip["target_character"]==json.loads((root/"reference.json").read_text())["partner"]
        assert clip["duration"]==1
        tracks=clip["actors"][0]["tracks"]
        assert len(tracks)>=16
        pelvis=next(track for track in tracks if track["bone"]=="Bip001_Pelvis")
        assert math.dist(pelvis["keys"][0]["position"],pelvis["keys"][-1]["position"])>.05
        return tracks


def main():
    worker=Path(sys.argv[1]).resolve(strict=True)
    scratch=Path(sys.argv[2])
    with tempfile.TemporaryDirectory(dir=scratch) as directory:
        root=Path(directory)
        (root/"reference.json").write_text(json.dumps(reference()),encoding="utf-8")
        invoke(worker,root,"測試動作.vmd",vmd())
        tracks=invoke(worker,root,"leg-ik.vmd",vmd(ik=True))
        # Blender 5.2.2 and the bundled MMD profile, evaluated on this generated fixture.
        blender={
            "Thigh":((.854707,.113781,.314543,.396978),(.675214,-.010469,-.068893,.734323)),
            "Calf":((-.654299,0,0,.756236),(-.303499,0,0,.952832)),
            "Foot":((-.417788,.323334,-.088155,.844475),(-.516999,-.101333,.027628,.849518)),
        }
        for bone,(first,last) in blender.items():
            keys=next(t["keys"] for t in tracks if t["bone"]=="Bip001_L_"+bone)
            for key,expected in ((keys[0],first),(keys[-1],last)):
                actual=key["rotation"]
                dot=abs(sum(a*b for a,b in zip(actual,expected)))/math.hypot(*actual)/math.hypot(*expected)
                angle=math.degrees(2*math.acos(min(1,dot)))
                assert angle<1,(bone,key["time"],angle)
        invoke(worker,root,"測試骨架.fbx",fbx())
        # Sibling Spine/Pelvis hierarchy under common root (MMD/Maya/Biped FBX style)
        invoke(worker,root,"sibling-spine.fbx",fbx(sibling_spine=True))
        # VMD with zero quaternion (0,0,0,0) and trailing 0x00 EOF padding
        invoke(worker,root,"zero-quat-pad.vmd",vmd(zero_quat=True,trailing_padding=3))
        # VMD squat without explicit foot IK keys still engages grounded leg IK
        squat_tracks=invoke(worker,root,"squat-ik.vmd",vmd(squat=True))
        calf_keys=next(t["keys"] for t in squat_tracks if t["bone"]=="Bip001_L_Calf")
        q0,q1=calf_keys[0]["rotation"],calf_keys[-1]["rotation"]
        knee_bend=math.degrees(2*math.acos(min(1,abs(sum(a*b for a,b in zip(q0,q1))))))
        assert knee_bend>10,("Expected grounded leg IK knee flexion during squat",knee_bend)
        invoke(worker,root,"truncated.vmd",vmd()[:139],False)
        invoke(worker,root,"invalid.fbx",b"not an FBX",False)
        # Hidden zero-scaled and mirrored secondary SkinnedMeshRenderer palettes must be skipped cleanly
        with_hidden=reference()
        zero_mat=[[0,0,0,0],[0,0,0,0],[0,0,0,0],[0,0,0,1]]
        mirrored_mat=[[-1,0,0,0],[0,1,0,0],[0,0,1,0],[0,0,0,1]]
        with_hidden["mesh_bindposes"].append({"actor":1,"root_world_to_local":matrix(),"renderer_local_to_world":zero_mat,"bones":with_hidden["mesh_bindposes"][0]["bones"]})
        with_hidden["mesh_bindposes"].append({"actor":1,"root_world_to_local":matrix(),"renderer_local_to_world":mirrored_mat,"bones":with_hidden["mesh_bindposes"][0]["bones"]})
        (root/"reference.json").write_text(json.dumps(with_hidden),encoding="utf-8")
        invoke(worker,root,"hidden-renderer-vmd.vmd",vmd())
        invoke(worker,root,"hidden-renderer-fbx.fbx",fbx())
        target=reference()
        driver=next(b for b in target["bones"] if b["key"]=="L_Thigh")
        palette=target["mesh_bindposes"][0]["bones"]
        bind=next(b for b in palette if b["key"]==driver["key"])
        palette.remove(bind)
        twist=dict(driver, key="thigh_twist", name=driver["name"]+"_SP_twist_0", parent_key=driver["key"])
        target["bones"].append(twist)
        palette.append(dict(bind, key=twist["key"], name=twist["name"]))
        (root/"reference.json").write_text(json.dumps(target),encoding="utf-8")
        for name, data in (("indirect-fbx.fbx",fbx()),("indirect-vmd.vmd",vmd())):
            tracks=invoke(worker,root,name,data)
            track=next(t for t in tracks if t["bone"]=="Bip001_L_Thigh")
            assert track["bone_path"]=="L_Thigh"
        twist["world_matrix"]=matrix(100,0,0)
        (root/"reference.json").write_text(json.dumps(target),encoding="utf-8")
        invoke(worker,root,"offset-twist.vmd",vmd(),False)
        twist["name"]=palette[-1]["name"]=driver["name"]+"_bend_jnt"
        twist["world_matrix"]=matrix(*driver["world_position"])
        # Small idle capture twist (0.5 deg) works across any character
        angle=math.radians(.5)
        for row, values in enumerate(((math.cos(angle),-math.sin(angle)),
                                      (math.sin(angle),math.cos(angle)))):
            twist["world_matrix"][row][:2]=values
        target["partner"]="chr_test"
        (root/"reference.json").write_text(json.dumps(target),encoding="utf-8")
        invoke(worker,root,"small-twist-any.vmd",vmd(),True)
        # Large misaligned orientation (45 deg) still fails closed on unverified rigs, passes on verified prefab
        big_angle=math.radians(45)
        for row, values in enumerate(((math.cos(big_angle),-math.sin(big_angle)),
                                      (math.sin(big_angle),math.cos(big_angle)))):
            twist["world_matrix"][row][:2]=values
        for character, expected in (("chr_test",False),("chr_0036_jsspsi",True)):
            target["partner"]=character
            (root/"reference.json").write_text(json.dumps(target),encoding="utf-8")
            invoke(worker,root,character+".vmd",vmd(),expected)
        # Animated ribbon bend-joint translation + shifted Shadow_Proxy / secondary cloth palettes must still pass on Si,
        # while an unverified rig with a 10 mm offset still fails closed.
        twist["world_matrix"][0][3]+=.01
        twist["local_position"]=[.01,0,0]
        target["partner"]="chr_test"
        (root/"reference.json").write_text(json.dumps(target),encoding="utf-8")
        invoke(worker,root,"offset-unverified-bend.vmd",vmd(),False)
        target["partner"]="chr_0036_jsspsi"
        target["mesh_bindposes"][0]["renderer"]="S_actor_jsspsi_body_01_lod0"
        shifted_shadow={"actor":1,"renderer":"S_actor_jsspsi_body_01_shadowProxyDesktop",
                        "root_world_to_local":matrix(),"renderer_local_to_world":matrix(.05,-.02,.03),
                        "bones":target["mesh_bindposes"][0]["bones"]}
        shifted_cloth={"actor":1,"renderer":"S_actor_jsspsi_cloth_01_lod2",
                       "root_world_to_local":matrix(),"renderer_local_to_world":matrix(.02,0,0),
                       "bones":[b for b in target["mesh_bindposes"][0]["bones"] if b["key"]==twist["key"]]}
        target["mesh_bindposes"]=[shifted_shadow, target["mesh_bindposes"][0], shifted_cloth]
        (root/"reference.json").write_text(json.dumps(target),encoding="utf-8")
        invoke(worker,root,"si-animated-bend-fbx.fbx",fbx(),True)
        invoke(worker,root,"si-animated-bend-vmd.vmd",vmd(),True)
    print("PASS: native VMD and FBX motion, VMD leg and toe IK, Unicode paths and malformed inputs")


if __name__=="__main__":
    main()
