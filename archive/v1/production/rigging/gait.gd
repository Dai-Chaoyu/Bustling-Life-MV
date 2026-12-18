extends SceneTree
# Sagittal plane, one unit per 1/1000 of character height. Pose the other
# side half a stride later. Both sides share the same pelvis height.
const SAMPLES := 960
const PACE := [740., 688., 1130.]
const SUPPORT := [0.60, 0.61, 0.318]
const START := [195., 176., 173.]
const HIP := [524., 467., 363.]
const LIFT := [14., 11., 28.]
const FOOT := [52., 48., 39.]
const LEGS := [Vector2(247,246), Vector2(248,242), Vector2(198,195)]
const ARMS := [Vector2(179,178), Vector2(199,185), Vector2(142,142)]
var rig := Skeleton2D.new()
var stack := SkeletonModificationStack2D.new()
var max_error := 0.0
var max_reach := 0.0
var min_bend := 999.
var max_step := 0.0
var kept := true
var cache := ""
var log_lines := PackedStringArray()

func _initialize() -> void:
    cache = OS.get_cmdline_user_args()[0]
    run.call_deferred()

func bone(parent: Node2D, label: String, pos: Vector2, length: float) -> Bone2D:
    var node := Bone2D.new()
    node.name = label
    node.set_autocalculate_length_and_angle(false)
    node.set_length(length)
    node.set_bone_angle(0.)
    node.position = pos
    node.rest = node.transform
    parent.add_child(node)
    return node

func chain(label: String, length: Vector2, flip: bool) -> Array:
    var target := Node2D.new()
    target.name = label + "_target"
    rig.add_child(target)
    target.position = Vector2(100., 250.)
    var a := bone(rig, label, Vector2.ZERO, length.x)
    var b := bone(a, label + "_hinge", Vector2(length.x,0.), length.y)
    var solver := SkeletonModification2DTwoBoneIK.new()
    solver.target_nodepath = rig.get_path_to(target)
    solver.set_joint_one_bone2d_node(rig.get_path_to(a))
    solver.set_joint_two_bone2d_node(rig.get_path_to(b))
    solver.flip_bend_direction = flip
    solver.enabled = true
    stack.add_modification(solver)
    return [target,a,b]

func evaluate(nodes: Array, origin: Vector2) -> Array:
    var distal: Bone2D = nodes[2]
    var end := distal.to_global(Vector2(distal.get_length(), 0))
    var err := end.distance_to(nodes[0].position)
    max_error = maxf(max_error,err)
    if err > 0.01: kept=false
    var reach: float = end.length()/(nodes[1].get_length()+distal.get_length())
    max_reach = maxf(max_reach,reach)
    min_bend = minf(min_bend,absf(rad_to_deg(distal.rotation)))
    return [origin,origin+distal.global_position,origin+end]

func sample(t: float, index: int, leg: Array, arm: Array) -> PackedVector2Array:
    var child := index==2
    var hill := index==1
    var stride: float = PACE[index]
    var support: float = SUPPORT[index]
    var pass_time := clampf((t-support)/(1.-support),0.,1.)
    var angle := TAU*t
    var swing := sin(PI*pass_time)
    var arc := smoothstep(0.,1.,pass_time)
    var foot_mark: float = START[index]+stride*(arc-t)
    var pitch := lerpf(-.148,0.,smoothstep(0.,.082,t))
    pitch += (.98 if child else .812)*smoothstep(support-(.141 if index==0 else .169),support+.026,t)
    pitch -= (1.128 if child else .96)*smoothstep(support+.078,.965,t)
    var grounded := foot_mark
    var pivot := (92. if child else 106.) if pitch>=0 else (-32. if child else -39.)
    var lift := (111. if child else (79. if hill else 42.))*swing*swing
    var floor_pin := Vector2(grounded+pivot,-lift)
    var ankle := floor_pin - Vector2(pivot,FOOT[index]).rotated(pitch)
    var pelvis_y: float = HIP[index]-LIFT[index]*cos((t-(.149 if child else (.114 if hill else .046)))*TAU*2)
    var pelvis := Vector2((14. if child else 17.)*cos(angle-.055),-pelvis_y)
    var shoulder := Vector2((83. if child else (62. if hill else 21.))-19.*cos(angle-.096),
                             -pelvis_y-(399. if child else (362. if hill else 284.)))
    var arm_pitch := (.695 if child else (.237 if hill else .342))*cos(angle-.34)
    var forearm := (.97 if child else .40)+.09*sin(angle-.53)
    var hand := Vector2(0.,ARMS[index].x).rotated(arm_pitch+forearm*.23)
    hand += Vector2(0.,ARMS[index].y).rotated(arm_pitch-forearm*.77)
    leg[0].position = ankle-pelvis
    arm[0].position = hand
    rig.execute_modifications(1./120.,0)
    var low := evaluate(leg,pelvis)
    var high := evaluate(arm,shoulder)
    # The far arm swings freely. The near one supports the lantern pole.
    arm[0].position = Vector2(219.+11.*sin(angle),68.+16.*cos(angle-.22))
    rig.execute_modifications(1./120.,0)
    var held := evaluate(arm,shoulder)
    var toe := ankle+Vector2(92. if child else 106.,FOOT[index]).rotated(pitch)
    var heel := ankle+Vector2(-32. if child else -39.,FOOT[index]).rotated(pitch)
    if t <= support:
        var sole: Vector2 = low[2]+Vector2(pivot,FOOT[index]).rotated(pitch)
        var slip := (sole+Vector2(stride*t-pivot,0)).distance_to(Vector2(START[index],0))
        max_step=maxf(max_step,slip)
        if slip>.01: kept=false
    return PackedVector2Array([low[0],low[1],low[2],toe,heel,high[0],high[1],high[2],held[1],held[2]])

func run() -> void:
    root.add_child(rig)
    var legs := []
    var arms := []
    for i in range(3):
        legs.append(chain("Thigh"+str(i),LEGS[i],false))
        arms.append(chain("UpperArm"+str(i),ARMS[i],true))
    await process_frame
    rig.set_modification_stack(stack)
    stack.enabled = true
    await process_frame
    var out := PackedByteArray()
    for i in range(3):
        max_error=0.
        min_bend=999.
        max_reach=0.
        max_step=0.
        var largest := 0
        var final_error := 0.
        var previous := sample(1.-1./SAMPLES,i,legs[i],arms[i])
        var worst_joint := 0.
        for n in range(SAMPLES):
            var pose := sample(n/float(SAMPLES),i,legs[i],arms[i])
            if max_error>final_error:
                largest=n
                final_error=max_error
            var clean := pose.duplicate()
            for k in range(pose.size()):
                worst_joint=maxf(worst_joint,pose[k].distance_to(previous[k]))
                pose[k]*=Vector2(.001,-.001)
            previous=clean
            out.append_array(pose.to_byte_array())
        var line := "gait %d | IK error %.6f at %d | stance error %.6f | reach %.6f | min angle %.2f | max delta %.3f" % [i,max_error,largest,max_step,max_reach,min_bend,worst_joint]
        if worst_joint>8. or min_bend<1.: kept=false
        print(line)
        log_lines.append(line)
    if not kept:
        quit(3)
        return
    var file := FileAccess.open(cache+"/walk.bin",FileAccess.WRITE)
    file.store_buffer(out)
    file.close()
    var summary := FileAccess.open(cache+"/gait-check.txt",FileAccess.WRITE)
    summary.store_string(Engine.get_version_info().string+"\n"+"\n".join(log_lines)+"\n")
    summary.close()
    quit()
