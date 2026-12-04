"""Rigid cartridge carrier for all three stock GasCanister neck-mounted models."""

from math import cos, pi, sin, tau


def _annulus(lod, gas, profile, sides, surface):
    """Closed surface of revolution. The section walks up its outside edge first."""
    x,y,z=gas
    points=[(x+r*cos(tau*i/sides),y+h,z+r*sin(tau*i/sides))
            for h,r in profile for i in range(sides)]
    faces=[]
    for j in range(len(profile)):
        next_j=(j+1)%len(profile)
        for i in range(sides):
            n=(i+1)%sides
            faces.append((j*sides+i,j*sides+n,next_j*sides+n,next_j*sides+i))
    # With the model's left-handed winding, the outer face points into the solid.
    lod.geometry(points,faces,surface)


def gas_mount(lod,sides,gas):
    """Seat the shared stock valve in a braced overhead connector.

    The models hang from an unchanged neck origin. Their actual bodies range from
    86.97 to 191.97 mm tall and have different widths, so the tray is a catch.
    """
    x,y,z=gas
    near=lod.resolution!=5
    ring_sides=32 if near else 20
    # Keep both service sides open. A rear channel carries the valve load down
    # to the tray, which straddles the stock under-seat transverse bearing rails.
    lod.box((x-.076,.136,z-.109),(x+.076,.149,z+.104),"blue")
    lod.box((x-.069,.148,z-.105),(x+.069,.155,z-.087),"steel")
    rear=z-.093
    lod.box((x-.027,.150,rear-.005),(x+.027,y+.024,rear+.005),"blue")
    for sign in (-1,1):
        xx=x+sign*.027
        lod.plate_x(xx-.0018,xx+.0018,[(.152,rear-.004),(.152,rear+.010),
            (y+.009,rear+.010),(y+.023,rear+.020),(y+.023,rear-.004)],"blue")
        # The weld brackets stay behind the maximum 66.2 mm bottle radius.
        lod.plate_x(xx-.002,xx+.002,[(.154,rear+.006),(.154,rear+.024),
            (.198,rear+.007)],"steel")
    lod.box((x-.028,y+.016,rear-.005),(x+.028,y+.024,z+.011),"blue")
    # Two raised gussets sit on top of the bridge and meet the upright and beam.
    for sign in (-1,1):
        xx=x+sign*.025
        lod.plate_x(xx-.0018,xx+.0018,[(y+.024,rear),(y+.035,rear),
                    (y+.025,z-.025),(y+.024,z-.025)],"steel")
    # Stock near-LOD measurements: rolled crown near r=.0128 and common
    # stem r=.0033. The gasket overlaps the housing but clears the visible crown.
    _annulus(lod,gas,[(-.0022,.0172),(-.0006,.0193),(.007,.0193),(.0084,.0174),
                      (.0084,.0135),(-.0006,.0135),(-.0022,.0138)],ring_sides,"grip")
    _annulus(lod,gas,[(.005,.0188),(.0065,.0205),(.0135,.0205),(.015,.0176),
                      (.015,.005),(.005,.005)],ring_sides,"brass")
    # Broad nuts carry into the bridge above the coaxial connector.
    _annulus(lod,gas,[(.012,.016),(.0135,.018),(.020,.018),(.021,.015),
                      (.021,.005),(.012,.005)],6,"steel")
    if near:
        for sign in (-1,1):
            xx=x+sign*.049
            lod.tube((xx,.154,rear),(xx,.157,rear),.009,"dark",12)
            lod.tube((xx,.157,rear),(xx,.161,rear),.006, "steel",6)
        for i in range(12):
            a=tau*i/12+pi/12
            xx,zz=x+.0201*cos(a),z+.0201*sin(a)
            lod.tube((xx,y+.0075,zz),(xx,y+.0123,zz),.00135,"brass",5)
    lod.socket_proxy("gas",gas)
