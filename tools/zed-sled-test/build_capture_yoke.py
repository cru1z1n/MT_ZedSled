"""Rigid, render-only DayZ pieces for the Zed Sled's chest harness and tow arm."""

from math import asin, copysign, cos, degrees, radians, sin, tau


PARK = (0, .611, 1.245)
PARK_CLEAR = (0, .611, 1.745)
LINE_GUIDE = (0, .611, .930)
ARM_PIVOT = (-.349, .166, .398)
ARM_PARK_TIP = (-.349, .166, -.342)
EYE = (0, 0, -.270)  # Receiver position with the traveler parked at the back.
WAIST_SIDE = (.211, 0, 0)
WAIST_BACK = (0, 0, -.174)
TRAVELER_EYE = (0, 0, -.096)
TIP_ANGLE = 180 - degrees(asin((.004/.202)**1.25))
JAW_Z = .165*abs(cos(radians(TIP_ANGLE)))**.8
CHEEK_PIVOTS = {side: (side*.114, 0, -.175) for side in (-1, 1)}
HOST_MEMORY = {
    "capture_yoke_park": PARK, "capture_yoke_clear": PARK_CLEAR, "capture_line_guide": LINE_GUIDE,
    "capture_arm_pivot": ARM_PIVOT, "capture_arm_park_tip": ARM_PARK_TIP,
}


def oval(lod, center, radius_x, radius_y, tube, surface, segments, sides):
    """Closed eye in the XY plane; there is a genuine opening for the line."""
    x,y,z=center
    points=[(x+radius_x*cos(i*tau/segments),y+radius_y*sin(i*tau/segments),z)
            for i in range(segments+1)]
    lod.lead(points,tube,surface,sides,smooth=True)


def pad(lod,path,half_width,half_height,surface,sides):
    """Follow an XZ curve with an upholstered, flat-sided rolled section."""
    vertices=[]; normals=[]; faces=[]
    lengths=[0.]
    for i,(x,y,z) in enumerate(path):
        a=path[max(0,i-1)]; b=path[min(len(path)-1,i+1)]
        dx=b[0]-a[0]; dz=b[2]-a[2]; mag=(dx*dx+dz*dz)**.5
        out=(dz/mag,-dx/mag)
        if i:
            previous=path[i-1]
            lengths.append(lengths[-1]+sum((u-v)**2 for u,v in zip(previous,path[i]))**.5)
        for j in range(sides):
            angle=j*tau/sides
            h=cos(angle);v=sin(angle)
            h=(1 if h>=0 else -1)*abs(h)**.57
            v=(1 if v>=0 else -1)*abs(v)**.57
            vertices.append((x+out[0]*half_width*h,y+half_height*v,z+out[1]*half_width*h))
            nh=h*abs(h)/half_width;nv=v*abs(v)/half_height; mag=(nh*nh+nv*nv)**.5
            normals.append((-out[0]*nh/mag,-nv/mag,-out[1]*nh/mag))
    first=len(lod.faces)
    u0,v0,u1,v1=lod.surface_uvs(surface)
    for i in range(len(path)-1):
        for j in range(sides):
            k=(j+1)%sides;a=i*sides+j;b=i*sides+k
            face=(a,a+sides,b+sides,b)
            lo=u0+(u1-u0)*lengths[i]/lengths[-1];hi=u0+(u1-u0)*lengths[i+1]/lengths[-1]
            v=v0+(v1-v0)*j/sides;vv=v0+(v1-v0)*(j+1)/sides
            lod.corner_normals[first+len(faces)]=tuple(normals[q] for q in face)
            lod.corner_uvs[first+len(faces)]=((lo,v),(hi,v),(hi,vv),(lo,vv))
            faces.append(face)
    end=(len(path)-1)*sides
    for j in range(1,sides-1):
        faces.extend(((0,j,j+1),(end,end+j+1,end+j)))
    lod.geometry(vertices,faces,surface)


def waist_arc(angles,side=1,lining=False):
    # 2.5-exponent cross section follows the waist's flat front and softer flanks.
    rx,rz=(.198,.163) if lining else (.202,.165)
    pts=[]
    for angle in angles:
        a=radians(angle); x=sin(a); z=-cos(a)
        pts.append((side*rx*copysign(abs(x)**.8,x),0,rz*copysign(abs(z)**.8,z)))
    return pts


def yoke(lod,sides):
    rim=(-33,-24,-12,0,12,24,33)
    pad(lod,waist_arc(rim),.009,.018,"blue",8)
    pad(lod,waist_arc(rim,lining=True),.008,.020,"grip",8 if lod.resolution!=5 else 6)
    for sign in (-1,1):
        x=sign*.114
        for yy in (-.015,.015):
            lod.lead([(sign*.088,yy,-.151),(sign*.102,yy,-.165),(x,yy,-.175)],
                     .0065,"blue",sides,smooth=True)
        lod.tube((x,-.024,-.175),(x,.024,-.175),.010,"steel",sides)
        for y in (-.025,.025):
            lod.tube((x,y-.002,-.175),(x,y+.002,-.175),.015,"brass",sides)


def waist_eye(lod,sides):
    # The saddle moves around the exterior while the belt stays aligned to the hips.
    close=lod.resolution!=5
    lod.box((-.034,-.013,-.009),(.034,.013,0),"blue")
    for sign in (-1,1):
        for y in (-.015,.015):
            lod.tube((sign*.027,y-.003,-.003),(sign*.027,y+.003,-.003),.006,"brass",sides)
        lod.lead([(sign*.027,0,-.005),(sign*.033,-.006,-.040),
                  (sign*.034,-.018,-.090)],.0075,"red",sides,smooth=True)
    oval(lod,TRAVELER_EYE,.042,.033,.008,"steel",24 if close else 12,sides)
    for start,finish in ((.04,.19),(.30,.44)):
        arc=[(.042*cos(tau*t),.033*sin(tau*t),TRAVELER_EYE[2]) for t in
             (start,start+(finish-start)/3,start+2*(finish-start)/3,finish)]
        lod.lead(arc,.0087,"signal_tape",sides,smooth=True)


def cheek(lod,sides,side):
    close=lod.resolution!=5
    stations=(36,45,55,67,78,90,102,114,126,138,150,160,169,175,TIP_ANGLE)
    pad(lod,waist_arc(stations,side),.009,.018,"red",8 if close else 6)
    for angles in ((36,45,55,67,78,88),(92,102,114,126,138,147),(151,160,169,175,TIP_ANGLE)):
        pad(lod,waist_arc(angles,side,True),.008,.020,"grip",8 if close else 6)
    tape=[(1.032*x,y,1.044*z) for x,y,z in waist_arc((107,115,123,133),side)]
    pad(lod,tape,.003,.0125,"signal_tape",8)
    x=side*.114
    lod.tube((x,-.017,-.175),(x,.017,-.175),.018,"blue",sides)
    lod.lead([(x,0,-.175),(side*.121,0,-.162),waist_arc((38,),side)[0]],
             .008,"steel",sides,smooth=True)
    # Two tapered clasp plates nearly meet at the centreline.
    clasp=waist_arc((160,169,175,TIP_ANGLE),side)
    pad(lod,[(x,y,z+.006) for x,y,z in clasp],.005,.0175,"blue",8)
    if close:
        for sign in (-1,1):
            lod.tube((x,sign*.021,-.175),(x,sign*.026,-.175),.010,"steel",8)
        for a in (59,98,154):
            x,_,z=waist_arc((a,),side)[0]; mag=(x*x+z*z)**.5
            lod.tube((x+(.007*x/mag),0,z+(.007*z/mag)),
                     (x+(.011*x/mag),0,z+(.011*z/mag)),.0035,"steel",6)


def arm(lod,sides):
    close=lod.resolution!=5
    # The open rectangular sleeve has a real passage for the sliding bright inner bar.
    for sign in (-1,1):
        x=sign*.022
        lod.box((x-.003,-.018,.037),(x+.003,.018,.670),"blue")
        y=sign*.016
        lod.box((-.019,y-.002,.037),(.019,y+.002,.670),"blue")
    for z in (.065,.376,.634):
        for sign in (-1,1):
            x=sign*.025
            lod.box((x-.0015,-.020,z),(x+.0015,.020,z+.021),"signal_tape" if z==.376 else "steel")
            y=sign*.019
            lod.box((-.024,y-.0015,z),(.024,y+.0015,z+.021),"signal_tape" if z==.376 else "steel")
    lod.turned_x([(-.031,.012),(-.028,.021),(-.022,.023),(.022,.023),(.028,.021),(.031,.012)],0,0,sides,"steel")
    for sign in (-1,1):
        x=sign*.020
        lod.plate_x(x-.004,x+.004,[(-.011,-.009),(-.020,.012),(-.017,.066),
                                  (.017,.066),(.020,.012),(.011,-.009)],"red")
        # The two flared end guards protect the nested coupling while leaving its
        # throat open. They terminate at the helper's measured tip station.
        lod.lead([(sign*.022,0,.646),(sign*.031,0,.667),
                  (sign*.036,0,.706),(sign*.036,0,.736)],.004,"steel",sides,smooth=True)
        lod.tube((sign*.036,0,.728),(sign*.036,0,.740),.0045,"signal_tape",sides)
    if close:
        for z in (.110,.595):
            lod.tube((-.026,0,z),(-.030,0,z),.0055,"steel",6)


def arm_end(lod,sides):
    close=lod.resolution!=5
    lod.shell([(0,.010,-.008,.008,.002),(.012,.014,-.010,.010,.0025),
               (.618,.014,-.010,.010,.0025),(.626,.010,-.008,.008,.002)],"steel")
    lod.shell([(.605,.015,-.011,.011,.002),(.622,.015,-.011,.011,.002)],"dark")
    for sign in (-1,1):
        lod.lead([(sign*.006,0,.621),(sign*.021,0,.638),(sign*.022,0,.661),
                  (sign*.013,0,.679),(sign*.005,0,.687)],.0065,"brass",sides,smooth=True)
    lod.tube((-.010,0,.685),(.010,0,.685),.007,"steel",8 if close else 6)


def cradle_leaf(lod,stations,surface):
    """Folded open-ended channel. Its tapered return edges catch the light."""
    points=[]
    for x,y,z,half_width,depth in stations:
        for dx,dy in ((-half_width,0),(half_width,0),(half_width,-depth),
                      (half_width-.003,-depth),(half_width-.003,-.0035),
                      (-half_width+.003,-.0035),(-half_width+.003,-depth),(-half_width,-depth)):
            points.append((x+dx,y+dy,z))
    faces=[]
    for k in range(len(stations)-1):
        for j in range(8):
            i=k*8+j;n=k*8+(j+1)%8
            faces.append((i,n,n+8,i+8))
    for start,reverse in ((0,True),(len(points)-8,False)):
        for quad in ((0,1,4,5),(1,2,3,4),(0,5,6,7)):
            row=tuple(start+j for j in quad)
            faces.append(row[::-1] if reverse else row)
    lod.geometry(points,faces,surface)


def face_cup(lod,sides):
    # Shallow painted recess over the sealed face of the existing game prop.
    # The central tow line remains visible above a separate blunt keeper.
    count=24 if lod.resolution!=5 else 12
    axial=((.919,.052),(.923,.055),(.934,.054),(.938,.049),(.938,.043),
           (.934,.040),(.924,.038))
    points=[(r*cos(tau*i/count),.611+r*sin(tau*i/count),z) for z,r in axial for i in range(count)]
    side_faces=[]
    for row in range(len(axial)-1):
        for i in range(count):
            a=row*count+i;b=row*count+(i+1)%count
            side_faces.append((a,a+count,b+count,b))
    lod.geometry(points,side_faces,"steel")
    lod.tube((0,.611,.9234),(0,.611,.9242),.039,"dark",count)
    lod.tube((.011,.584,.916),(.011,.584,.953),.0085,"steel",sides)
    lod.tube((.011,.584,.949),(.011,.584,.955),.010,"brass",6)
    lod.plate_x(.006,.016,[(.537,.942),(.541,.956),(.584,.956),(.588,.947),(.574,.941)],"blue")


def front_cradle(lod,sides):
    close=lod.resolution!=5
    # Separate arms leave the line, central eye and front departure lane open.
    for sign in (-1,1):
        cradle_leaf(lod,[(sign*x,y,z,w,h) for x,y,z,w,h in (
            (.087,.507,.505,.014,.022),(.088,.518,.620,.015,.025),
            (.098,.530,.771,.014,.024),(.122,.541,.945,.014,.022),
            (.164,.550,1.089,.013,.019),(.192,.552,1.198,.013,.016),
            (.192,.552,1.288,.012,.014))],"blue")
        # A short diagonal meets the existing front tower, giving the arm a
        # second visible mounting point. The collar rests on two rubber pads.
        lod.lead([(sign*.139,.387,.528),(sign*.138,.409,.593),
                  (sign*.123,.479,.727),(sign*.104,.523,.787)],.008,"blue",sides)
        x=sign*.192
        lod.plate_x(x-.009,x+.009,[(.550,1.205),(.557,1.202),(.582,1.216),
                    (.585,1.263),(.579,1.270),(.550,1.277)],"blue")
        lod.box((x-.016,.581,1.215),(x+.016,.590,1.270),"grip")
        if close:
            for z in (1.220,1.259):
                lod.tube((x-.014,.572,z),(x+.014,.572,z),.004,"steel",6)
            lod.tube((sign*.090,.517,.610),(sign*.090,.523,.610),.0065,"steel",6)
    lod.box((-.123,.519,.934),(.123,.542,.954),"blue")
    face_cup(lod,sides)


def carrier(lod,sides):
    close=lod.resolution!=5
    front_cradle(lod,sides)
    # Outboard bearing and the rear rest are both cantilevered off the left runner.
    for z,y in ((.398,.166),(-.259,.146)):
        lod.box((-.303,.036,z-.032),(-.249,.048,z+.032),"blue")
        lod.lead([(-.275,.048,z),(-.314,.066,z),(-.346,y-.037,z),(-.349,y-.014,z)],.011,"blue",sides)
        if close:
            for dz in (-.021,.021):
                lod.tube((-.273,.046,z+dz),(-.273,.052,z+dz),.006,"steel",6)
    lod.tube((-.349,.143,.398),(-.349,.158,.398),.021,"dark",sides)
    lod.box((-.375,.139,-.272),(-.323,.1445,-.246),"grip")
