"""The wilds' sway (977 wind's Custom node "Wind28"), shared by 977 (which makes the copies) and 981 sway (which brings copies made before
the list of 2026-12-19 to it).

P the vertex's world position, W its offset from the instance's pivot in the world's axes, T the time, S the wind (Strength x Sway28), D the
way it blows, R the instance's own random times MPC_RD_Wind's Phase30 (0: the phase by the pivot's place alone, as list 28 made it); a tree
(Kind 0) bent by (h / RefH)^1.5 up to 3 x RefH, a grass or plant (Kind 1) by saturate(h / RefH)^1.5; the bend leans along the wind and a
little across it, eased down by the square of the bend over twice the height (the vertex keeps about its distance from the pivot); gust
fronts 24 m apart travel downwind at about 6.5 m/s, broken by each instance's own lag; the leaves flutter by their own place; every offset
at most MaxO (the materials' Nanite bound is 200 cm).

The list of 2026-12-19 ("the trees appear to be moving all in time with each other"): the phase by the place alone turned 0.3 of a turn
over 10 m, so a stand swayed together; R adds a whole turn of the instance's own, its frequency within 25 % (1 + 0.25 sin(40 R)) and a lag
on the gust's front (3 R radians). With R 0 the code is list 28's."""

DESC = "Wind28"
PHASE = "Phase30"

SWAY_HLSL = r"""float s = max(S, 0.0);
float2 dd = D.xy;
float dl = length(dd);
dd = dl > 0.01 ? dd / dl : float2(1.0, 0.0);
float2 cr = float2(-dd.y, dd.x);
float3 pv = P - W;
float ph = frac(dot(pv.xy, float2(0.000131, 0.000173))) * 6.2832 + R * 6.2832;
float fq = Freq * (1.0 + 0.25 * sin(R * 40.0));
float h = max(W.z, 0.0);
float r = h / max(RefH, 1.0);
float wt = Kind > 0.5 ? pow(saturate(r), 1.5) : pow(min(r, 3.0), 1.5);
float gf = 0.5 + 0.5 * sin(dot(pv.xy, dd) * 0.0026 - T * 1.7 + ph * 0.15 + R * 3.0);
float amp = (1.0 - 0.5 * Gust) + Gust * gf;
float osc = 0.62 + 0.38 * sin(T * fq + ph);
float b = Bend * s * amp * osc * wt;
float c = Bend * s * amp * wt * 0.22 * sin(T * fq * 1.37 + ph * 2.0);
float3 o = float3(dd * b + cr * c, 0.0);
o.z = -(b * b + c * c) / (2.0 * max(h, 10.0));
float a = T * (6.0 + 2.0 * fq) + dot(W, float3(0.013, 0.017, 0.011)) + ph;
float fl = Flutter * s * saturate(r * 2.0) * (0.5 + 0.5 * amp);
o += fl * float3(sin(a), sin(a * 1.31 + 1.0), 0.6 * sin(a * 0.73 + 2.0));
float L = length(o);
o *= L > MaxO ? MaxO / L : 1.0;
return o;"""


def ensure_phase(unreal, mpc, eal):
    """MPC_RD_Wind given Phase30 (default 1) once; True if it was added"""
    sps = list(mpc.get_editor_property("scalar_parameters"))
    if any(str(s.get_editor_property("parameter_name")) == PHASE for s in sps): return False
    sp = unreal.CollectionScalarParameter(); sp.set_editor_property("parameter_name", PHASE); sp.set_editor_property("default_value", 1.0)
    mpc.set_editor_property("scalar_parameters", sps + [sp])
    eal.save_loaded_asset(mpc, only_if_is_dirty=False)
    return True
