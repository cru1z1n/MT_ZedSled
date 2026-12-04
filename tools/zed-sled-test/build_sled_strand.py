"""Build the chair's salvaged C7 strand with native switchable lens sections."""

from math import cos, sin, sqrt
from pathlib import Path

from fit_sled_model import DATA, Lod, write_model
from build_capture_model import encode
from holiday_strand import CODES, COLORS, cross, minus, plus, surface_files, swept, times, unit


class ChairStrand(Lod):
    def surface_uvs(self, surface):
        return (0,0,1,1)

    def surface_files(self, surface):
        return surface_files("holiday_"+surface)


def cable(lod, points, radius, coarse, surface="cord", twin=False):
    sides = 4 if coarse else 7
    if not twin or coarse:
        vertices, faces = swept(points, [radius] * len(points), sides)
        lod.geometry(vertices, faces, surface)
        return

    strands = ([], [])
    travel = 0.0
    for index, point in enumerate(points):
        previous = points[max(0, index - 1)]
        following = points[min(len(points) - 1, index + 1)]
        along = unit(minus(following, previous))
        reference = (0, 1, 0) if abs(along[1]) < .85 else (0, 0, 1)
        side = unit(cross(along, reference))
        normal = cross(along, side)
        if index:
            segment = minus(point, previous)
            travel += sum(value * value for value in segment) ** .5
        twist = travel * 21
        offset = times(plus(times(side, cos(twist)), times(normal, sin(twist))), radius * .48)
        strands[0].append(plus(point, offset))
        strands[1].append(minus(point, offset))
    for strand in strands:
        vertices, faces = swept(strand, [radius * .57] * len(strand), sides)
        lod.geometry(vertices, faces, surface)


def lamp(lod, index, point, axis, coarse, small=False):
    def profile(heights, radii, surface, selection="", caps=True):
        scale = .79 if small else 1.
        stations = [plus(point, times(axis, height * scale)) for height in heights]
        vertices, faces = swept(stations, [r * scale for r in radii], sides, caps=caps)
        lod.geometry(vertices, faces, surface, selection)

    color = COLORS[(index - 1) % len(COLORS)]
    glass = "xlights_glass_" + CODES[color]
    sides = 5 if coarse else (7 if small else 11)
    if coarse:
        profile((0, .014), (.009, .010), "socket")
        profile((.014, .028, .051), (.008, .014, .001), color, glass, caps=False)
        return

    if small:
        # Shorter lamps clear the running boards. The rim is picked out in bronze.
        profile((-.002, .003, .012, .016), (.005, .008, .010, .0095), "socket")
        profile((.013, .016), (.0105,.0105), "pin", caps=False)
        profile((.016, .026, .034, .045, .051),
                (.008, .014, .014, .008, .001), color, glass)
        return

    # A flared moulded socket, a rolled metal rim and a rounded glass tip.
    profile((-.002, .001, .008, .013, .016), (.004, .0078, .0097, .0102, .0096), "socket")
    profile((.0135, .0145, .0165, .017), (.0095, .01045, .01045, .0091), "pin")
    profile((.016, .020, .025, .032, .039, .045, .049, .051),
            (.0082, .0115, .0135, .0140, .0123, .0085, .0043, .0011), color, glass)
    for height in (.004, .007, .010):
        profile((height, height + .0013), (.01015, .01015), "strap", caps=False)


def seat_point(side, z):
    # The moulded seat pan has 54 mm radius corners and a rolled skirt.
    corner = max(0., abs(z+.240) - .202)
    x = .215 + sqrt(max(0., .054**2-corner**2))
    return (side*x, .435, z)


def seat_clip(lod, side, z, coarse):
    x,y,_ = seat_point(side,z)
    cable(lod, [(x-side*.008,y+.005,z),(x+side*.003,y+.005,z),
                (x+side*.005,y,z),(x+side*.003,y-.005,z),
                (x-side*.008,y-.005,z)], .0021, coarse, "strap")


def ski_point(side, z):
    # The cord follows the runner and rises over the middle/front wooden bearers.
    stations = ((-.536,.045),(-.505,.041),(-.09,.040),(-.035,.041),
                (-.023,.083),(-.012,.087),(.061,.087),(.073,.083),
                (.087,.040),(.393,.040),(.417,.064),(.559,.065),
                (.585,.066),(.596,.085),(.612,.087))
    for (lo,a),(hi,b) in zip(stations, stations[1:]):
        if z <= hi:
            return (side*.300, a + (b-a)*max(0., (z-lo)/(hi-lo)), z)
    raise ValueError(f"Runner route ends at Z={stations[-1][0]}")


def runner_clip(lod, side, z, foot_y, coarse):
    x,y,_ = ski_point(side,z)
    # Flat return tabs land on the topsheet or timber. The bend captures the cable.
    cable(lod, [(x-side*.011,foot_y,z),(x-side*.006,foot_y,z),
                (x-side*.004,y+.002,z),(x,y+.005,z),
                (x+side*.004,y+.002,z),(x+side*.006,foot_y,z)],
          .0022, coarse, "strap")


def add_lower_rows(lod, upper_end, coarse):
    # Continue the existing string down the starboard chair upright. Both
    # sides hang from the underside of the rolled pan, below hands and thighs.
    seat_z = (-.040,-.085,-.123,-.180,-.25,-.298,-.351,-.397,
              -.438,-.454,-.473,-.488,-.494)
    starboard = [seat_point(1,z) for z in seat_z]
    port = [seat_point(-1,z) for z in reversed(seat_z)]
    cable(lod,[upper_end,(.320,.609,-.023),(.300,.573,-.032),
               (.274,.524,-.044),(.278,.482,-.050),starboard[0]],
          .0033, coarse)
    cable(lod,starboard+[(.201,.435,-.497),(0,.435,-.497),
                         (-.201,.435,-.497)]+port,.0033,coarse,twin=True)
    lamps=[]
    for side in (1,-1):
        for z in (-.085,-.180,-.298,-.397):
            lamps.append((seat_point(side,z),unit((side*.40,-.93,.15))))
        for z in (-.052,-.195,-.340,-.440):
            seat_clip(lod,side,z,coarse)
    # A short clipped downlead follows the outer face of the port front leg.
    cable(lod,[port[-1],(-.258,.405,-.031),(-.252,.368,-.035),
               (-.257,.285,-.018),(-.266,.204,-.003),(-.278,.133,.012),
               (-.287,.106,.024),ski_point(-1,.025)],.0035,coarse)

    light_z=(-.489,-.364,-.239,-.111,.131,.250,.373,.530)
    route_z=sorted(set(light_z+(-.536,-.505,-.09,-.035,-.023,-.012,.025,
        .061,.073,.087,.393,.417,.559,.585,.596,.612)))
    # Stay forwards of both boots and behind the fixed tow eye. The rear
    # crossover hugs the forward face of the rear wooden crosspiece.
    circuit = [ski_point(-1,z) for z in reversed(route_z) if z<=.025]
    circuit += [(-.300,.053,-.545),(-.296,.072,-.548),(-.279,.070,-.548),
                (-.184,.070,-.548),(0,.070,-.548),(.184,.070,-.548),
                (.279,.070,-.548),(.296,.072,-.548),(.300,.053,-.545)]
    circuit += [ski_point(1,z) for z in route_z]
    circuit += [(.293,.087,.621),(.273,.087,.622),(.174,.087,.622),
                (.061,.087,.622),(-.061,.087,.622),(-.174,.087,.622),
                (-.273,.087,.622),(-.293,.087,.621)]
    circuit += [ski_point(-1,z) for z in reversed(route_z) if z>=.025]
    cable(lod,circuit,.0032,coarse,twin=True)
    for side in (-1,1):
        for z in light_z:
            lamps.append((ski_point(side,z),unit((side*.05,.90,.42))))
        for z,foot_y in ((-.504,.034),(-.288,.033),(-.068,.033),(.025,.081),
                         (.184,.033),(.353,.033),(.494,.035),(.612,.081)):
            runner_clip(lod,side,z,foot_y,coarse)
        for x in (.061,.174):
            lamps.append(((side*x,.087,.622),unit((side*.10,.80,-.60))))
        for z in (-.548,.622):
            x=side*.125
            if z<0:
                cable(lod,[(x,.074,z-.007),(x,.074,z+.004),(x,.067,z+.004),
                           (x,.065,z-.007)],.0022,coarse,"strap")
            else:
                cable(lod,[(x,.081,z-.008),(x,.091,z-.003),(x,.091,z+.003),
                           (x,.081,z+.008)],.0022,coarse,"strap")
    for index,(point,axis) in enumerate(lamps,17):
        lamp(lod,index,point,axis,coarse,small=True)


def visual(resolution):
    coarse = resolution == 5
    lod = ChairStrand(resolution)

    def level(z):
        return .648 - .032 * ((z + .245) / .258) ** 2

    # Below the outer lip: seated hands rest above this run, push hands behind the backrest.
    zs=(-.015,-.108,-.205,-.303,-.4,-.481)
    port=[(-.334,level(z),z) for z in zs]
    back=[(-.277,.664,-.530),(-.266,.763,-.584),(-.230,.846,-.633),
          (-.15,.822,-.632),(-.065,.802,-.630),(0,.796,-.629),(.065,.802,-.630),
          (.15,.822,-.632),(.230,.846,-.633),(.266,.763,-.584),(.277,.664,-.530)]
    starboard=[(.334,level(z),z) for z in reversed(zs)]
    cable(lod, port + back + starboard, .0038, coarse, twin=True)
    feeder = [port[0], (-.296,.578,-.019), (-.265,.508,-.042), (-.232,.431,-.070),
              (-.207,.332,-.136), (-.190,.329,-.165), (-.159,.327,-.187),
              (-.14485,.323,-.18910)]
    cable(lod, feeder, .0042, coarse, twin=True)
    # The insulated splice leads to the front post, above the fitted battery lid.
    sleeve = [(-.194,.330,-.158), (-.190,.329,-.165), (-.183,.329,-.170)]
    cable(lod, sleeve, .0093, coarse, "socket")
    if not coarse:
        cable(lod, sleeve[:2], .0103, coarse, "strap")
    cap = [(-.14485,y,-.18910) for y in (.3178,.320,.324,.326)]
    vertices, faces = swept(cap, (.0064,.0083,.0083,.0068), 6 if coarse else 9)
    lod.geometry(vertices,faces,"socket")
    lamps=[]
    for side in (-1,1):
        for z in zs[1:5]:
            lamps.append(((side*.334,level(z),z),unit((side*.8,-.8,.1))))
    for x,y,z in (back[2],back[3],back[4],back[6],back[7],back[8],back[1],back[-2]):
        # Cant the right shoulder bulb outboard, between chair and reel flange.
        axis = (.94,-.40,-.14) if (x,y,z)==back[-2] else (x*.6,-1,-.79)
        lamps.append(((x,y,z),unit(axis)))
    for index, (point, axis) in enumerate(lamps, 1):
        lamp(lod, index, point, axis, coarse)
    for side in (-1,1):
        for z in (-.098,-.392):
            y=level(z)
            cable(lod, [(side*.319,y+.013,z), (side*.338,y+.008,z),
                        (side*.339,y-.006,z), (side*.324,y-.012,z)], .0033, coarse, "strap")
            if not coarse:
                lod.box((side*.339-.003, y-.008, z-.004),
                        (side*.339+.003, y-.002, z+.004), "socket")
    add_lower_rows(lod,starboard[-1],coarse)
    return encode(lod)


def build(output=DATA/"sled_xmas_strand.p3d"):
    mem=Lod(1e15)
    mem.geometry([(0,0,0)],[],group="mount")
    write_model(Path(output),257,[visual(r) for r in (1,5,1100)]+[encode(mem)])


if __name__=="__main__":
    build()
