"""Build the static capture sled and its two pivot-relative visual helpers."""

from io import BytesIO
from math import cos, sin, tau

from fit_sled_model import DATA, PREFIX, Lod, add_memory_selections, merge_visual, read_lod, read_model, tag_stage, write_model
from capture_gas_mount import gas_mount
from paint_capture_hardware import texture_bounds
from holiday_strand import plus, minus, times, cross, unit
import build_capture_yoke as yoke_art


LEVER_PIVOT = (.204, .85, -.71)
ANCHORS = {
    "capture_muzzle": (0, .61, .92),
    "capture_trigger": (.36, .95, -.68),
    "capture_crank": (.43, .74, -.68),
    "capture_operator": (.54, 0, -1.075),
    "capture_lever_pivot": LEVER_PIVOT,
    "capture_tow_exit": (0, .102, .752),
    **yoke_art.HOST_MEMORY,
}
DRUM_PIVOT = (.24, .74, -.68)
LATCH_PIVOT = (0, .173, .682)
BATTERY = (-.105,.145,-.29)
GAS = (.115,.364,-.265)


class CaptureHardware(Lod):
    def surface_uvs(self, surface):
        return texture_bounds("grip" if surface=="signal_tape" else surface)

    def surface_files(self, surface):
        if surface=="signal_tape":
            return "#(argb,8,8,3)color(0.86,0.56,0.035,1,CO)", PREFIX + r"\capture_hardware.rvmat"
        return PREFIX + r"\capture_hardware_co.paa", PREFIX + r"\capture_hardware.rvmat"

    def lead(self, points, radius, surface, sides=6, smooth=False):
        vertices=[]; faces=[]
        previous=None
        for i,point in enumerate(points):
            tangent=unit(minus(points[min(len(points)-1,i+1)],points[max(0,i-1)]))
            if previous is None:
                previous=cross(tangent,(0,1,0) if abs(tangent[1])<.85 else (0,0,1))
            along=sum(a*b for a,b in zip(previous,tangent))
            projected=minus(previous,times(tangent,along))
            if sum(c*c for c in projected)<1e-12:
                projected=cross(tangent,(0,1,0) if abs(tangent[1])<.85 else (0,0,1))
            u=unit(projected);v=cross(tangent,u);previous=u
            for j in range(sides):
                angle=tau*j/sides
                vertices.append(plus(point,plus(times(u,radius*cos(angle)),times(v,radius*sin(angle)))))
                if i:
                    a=(i-1)*sides+j;b=(i-1)*sides+(j+1)%sides
                    faces.append((a,a+sides,b+sides,b))
        for ring in (0,len(points)-1):
            center=len(vertices);vertices.append(points[ring])
            for j in range(sides):
                a=ring*sides+j;b=ring*sides+(j+1)%sides
                faces.append((center,b,a) if ring else (center,a,b))
        first=len(self.faces)
        self.geometry(vertices,faces,surface)
        if smooth:
            radials=[times(minus(vertices[i],points[i//sides]),-1/radius) for i in range(len(points)*sides)]
            for i,face in enumerate(faces[:(len(points)-1)*sides]):
                self.corner_normals[first+i]=tuple(radials[v] for v in face)

    def tube(self,a,b,radius,surface,sides=6,group=""):
        start=len(self.points);face=len(self.faces)
        super().tube(a,b,radius,surface,sides,group)
        if sides<8: return
        radials=[times(minus(self.points[start+j],a),-1/radius) for j in range(sides)]
        for j in range(sides):
            n=(j+1)%sides
            self.corner_normals[face+3*j]=(radials[j],radials[j],radials[n],radials[n])

    def shell(self, stations, surface):
        """Loft a folded, eight-corner casing along the sled."""
        rings=[]
        for z, half, bottom, top, bevel in stations:
            rings.extend([(-half+bevel,bottom,z),(half-bevel,bottom,z),(half,bottom+bevel,z),(half,top-bevel,z),
                          (half-bevel,top,z),(-half+bevel,top,z),(-half,top-bevel,z),(-half,bottom+bevel,z)])
        faces=[]
        for i in range(len(stations)-1):
            for j in range(8):
                a=i*8+j;b=i*8+(j+1)%8
                faces.append((a,a+8,b+8,b))
        end=(len(stations)-1)*8
        for j in range(1,7):
            faces.extend(((0,j,j+1),(end,end+j+1,end+j)))
        self.geometry(rings,faces,surface)

    def round_cover(self, stations, sides, surface):
        """A smooth sealed casing along Z with a continuous circumferential unwrap."""
        rings=[]
        for z,cy,rx,ry in stations:
            rings.extend((rx*cos(tau*i/sides),cy+ry*sin(tau*i/sides),z) for i in range(sides))
        normals=[]
        for j,(_,cy,rx,ry) in enumerate(stations):
            for i in range(sides):
                axial=minus(rings[min(j+1,len(stations)-1)*sides+i],rings[max(0,j-1)*sides+i])
                tangent=(-rx*sin(tau*i/sides),ry*cos(tau*i/sides),0)
                normals.append(unit(cross(axial,tangent)))
        faces=[];first=len(self.faces)
        u0,v0,u1,v1=texture_bounds(surface)
        for j,(z,*_) in enumerate(stations[:-1]):
            u=u0+(u1-u0)*(z-stations[0][0])/(stations[-1][0]-stations[0][0])
            uu=u0+(u1-u0)*(stations[j+1][0]-stations[0][0])/(stations[-1][0]-stations[0][0])
            for i in range(sides):
                a=j*sides+i;b=j*sides+(i+1)%sides
                face=(a,a+sides,b+sides,b)
                vi=v0+(v1-v0)*i/sides;vj=v0+(v1-v0)*(i+1)/sides
                self.corner_normals[first+len(faces)]=tuple(normals[n] for n in face)
                self.corner_uvs[first+len(faces)]=((u,vi),(uu,vi),(uu,vj),(u,vj))
                faces.append(face)
        for j in (0,len(stations)-1):
            z,cy,_,_=stations[j]
            center=len(rings);rings.append((0,cy,z))
            for i in range(sides):
                a=j*sides+i;b=j*sides+(i+1)%sides
                faces.append((center,b,a) if j else (center,a,b))
        self.geometry(rings,faces,surface)

    def plate_x(self, x0, x1, outline, surface):
        """Stamp a convex plate from a Y/Z outline; caps face outward on both sides."""
        loop=list(outline)
        if sum(y*q-p*z for (y,z),(p,q) in zip(loop,loop[1:]+loop[:1])) < 0:
            loop.reverse()
        count=len(loop)
        pts=[(x,y,z) for x in (x0,x1) for y,z in loop]
        faces=[]
        for i in range(count):
            k=(i+1)%count
            faces.append((i,i+count,k+count,k))
        for i in range(1,count-1):
            faces.extend(((0,i,i+1),(count,count+i+1,count+i)))
        self.geometry(pts,faces,surface)

    def turned_x(self, profile, y, z, sides, surface):
        start=len(self.points)
        first_face=len(self.faces)
        self.round_cover([(x,0,r,r) for x,r in profile],sides,surface)
        for i in range(start,len(self.points)):
            a,b,c=self.points[i]
            self.points[i]=(c,y+b,z-a)
        for i in range(first_face,len(self.faces)):
            if i in self.corner_normals:
                self.corner_normals[i]=tuple((c,b,-a) for a,b,c in self.corner_normals[i])

    def band(self, path, width_axis, width, thick, surface):
        """Flat folded strip. Keep the width of its grain across the webbing."""
        verts=[];faces=[];first=len(self.faces)
        lengths=[0.]
        for a,b in zip(path,path[1:]):
            lengths.append(lengths[-1]+sum((x-y)**2 for x,y in zip(a,b))**.5)
        half=times(width_axis,width*.5)
        u0,v0,u1,v1=texture_bounds(surface)
        closed=sum((a-b)**2 for a,b in zip(path[0],path[-1]))<1e-12
        for i,point in enumerate(path):
            if closed and i in (0,len(path)-1):
                tangent=unit(minus(path[1],path[-2]))
            else:
                tangent=unit(minus(path[min(i+1,len(path)-1)],path[max(0,i-1)]))
            out=times(unit(cross(tangent,width_axis)),thick*.5)
            verts.extend((plus(point,plus(half,out)),plus(point,minus(out,half)),
                          minus(point,plus(half,out)),plus(point,minus(half,out))))
            if i:
                for j in range(4):
                    a=(i-1)*4+j;b=(i-1)*4+(j+1)%4
                    faces.append((a,a+4,b+4,b))
                    u=u0+(u1-u0)*lengths[i-1]/lengths[-1];uu=u0+(u1-u0)*lengths[i]/lengths[-1]
                    self.corner_uvs[first+len(faces)-1]=((u,v0),(uu,v0),(uu,v1),(u,v1))
        if not closed:
            end=len(verts)-4
            faces.extend(((0,1,2,3),(end+3,end+2,end+1,end)))
        self.geometry(verts,faces,surface)

    def socket_proxy(self, name, p, up=(0,1,0), forward=(0,0,1)):
        self.geometry([p,plus(p,times(up,2)),plus(p,forward)],[(0,1,2)],group="proxy:\\"+PREFIX+"\\mt_zedsled_"+name+".001")

    def stage_until_here(self, stage):
        if not hasattr(self,"stage_ranges"):
            self.stage_ranges=[]
        start=self.stage_ranges[-1][2] if self.stage_ranges else 0
        self.stage_ranges.append((stage,start,len(self.faces)))

    def side_badge(self, x, y, z, length, height, name):
        # Vertices wind clockwise from the outside of the right-hand face.
        self.geometry([(x,y-height,z+length),(x,y-height,z-length),(x,y+height,z-length),(x,y+height,z+length)],
                      [(3,2,1,0)],name)
        u,v,U,V = texture_bounds(name)
        self.corner_uvs[len(self.faces)-1] = ((U,v),(u,v),(u,V),(U,V))


def storage(lod,sides):
    # Bearing rails physically meet the base of the deck chair on both sides.
    for z in (-.405,-.178):
        lod.box((-.278,.116,z-.014),(.277,.135,z+.014),"steel")
        for x in (-.256,.256):
            lod.box((x-.018,.035,z-.020),(x+.018,.128,z+.020),"blue")
    x,y,z=BATTERY
    lod.box((x-.088,y-.012,z-.140),(x+.088,y,z+.140),"blue")
    for sign in (-1,1):
        side=x+sign*.087
        lod.box((side-.004,y-.008,z-.14),(side+.004,y+.023,z+.14),"steel")
        # Stamped ears support the empty strap as well as the larger battery.
        lod.plate_x(side-.004,side+.004,[(y+.004,z-.038),(y+.004,z+.038),
                    (y+.157,z+.019),(y+.176,z+.012),(y+.176,z-.012),(y+.157,z-.019)],"blue")
    lod.band([(x-.086,y+.011,z),(x-.087,y+.160,z),(x-.079,y+.179,z),
              (x+.078,y+.179,z),(x+.087,y+.160,z),(x+.086,y+.011,z)],(0,0,1),.026,.003,"webbing")
    if lod.resolution!=5:
        p=x-.093
        lod.lead([(p,y+.065,z-.019),(p,y+.097,z-.019),(p,y+.103,z-.014),
                  (p,y+.103,z+.014),(p,y+.097,z+.019),(p,y+.065,z+.019),
                  (p,y+.061,z+.014),(p,y+.061,z-.014),(p,y+.065,z-.019)],.0034,"steel",6)
        lod.tube((p,y+.084,z-.020),(p,y+.084,z+.020),.0046,"brass",8)
    lod.socket_proxy("battery",BATTERY)
    from sled_assembly_art import rack_fixtures
    rack_fixtures(lod,sides)
    lod.stage_until_here("build_frame")
    # The two saddles support bare bark on either side of the wrapped handhold.
    # Their heights follow the moulded armrest and the rise of the parked shaft.
    for zz, foot, saddle in ((-.248,.690,.6961),(-.154,.687,.7062)):
        lod.box((.277,foot-.002,zz-.008),(.309,foot+.003,zz+.008),"blue")
        lod.box((.285,foot+.002,zz-.0045),(.298,saddle,zz+.0045),"dark")
        lod.lead([(.267,saddle+.0115,zz),(.274,saddle+.0055,zz),(.282,saddle+.0024,zz),
                  (.291,saddle,zz),(.300,saddle+.0024,zz),(.308,saddle+.0055,zz),
                  (.315,saddle+.0115,zz)],.0031,"brass",8 if lod.resolution!=5 else 6)
    lod.stage_until_here("build_chair")


def fixed_hardware(lod, sides):
    close=lod.resolution!=5
    for side in (-1,1):
        x=side*.258
        lod.box((x-.041,.037,.414),(x+.041,.056,.666),"steel")
        lod.lead([(x,.051,.446),(x,.105,.474),(side*.155,.368,.526),(side*.124,.496,.535)],.022,"blue",sides)
        lod.lead([(x,.049,.630),(x,.098,.622),(side*.155,.367,.540)],.016,"steel",sides)
        lod.lead([(x,.057,.593),(side*.195,.097,.637),(side*.076,.128,.681),(side*.035,.131,.678)],.012,"blue",sides)
        if close:
            for zz in (.43,.649):
                lod.tube((x,.054,zz),(x,.058,zz),.015,"dark",sides)
                lod.tube((x,.057,zz),(x,.066,zz),.011,"steel",6)
        lod.plate_x(x-.005,x+.005,[(.051,.443),(.054,.575),(.085,.560),(.134,.487)],"blue")
    lod.tube((-.225,.191,.489),(.225,.191,.489),.009,"steel",sides)
    lod.stage_until_here("build_frame")
    # A fixed fairlead at the existing tow point. Keep the rope exit open.
    lod.lead([(-.038,.13,.666),(-.035,.151,.674),(-.022,.159,.675),(.022,.159,.675),(.035,.151,.674),(.038,.13,.666)],.007,"brass",sides)
    latch_frame(lod,sides)
    front_cover(lod,sides)
    yoke_art.carrier(lod,sides)
    lod.stage_until_here("build_harpoon")

    # Fit the reel's tray to the moulded rear chair leg and outer back rail.
    lod.box((.209,.585,-.769),(.454,.614,-.580),"blue")
    for zz in (-.728,-.615):
        lod.lead([(.249,.444,-.502),(.284,.494,-.537),(.332,.589,zz)],.014,"steel",sides)
    cheek=[(.610,-.754),(.648,-.755),(.755,-.709),(.777,-.689),(.777,-.675),
           (.763,-.660),(.663,-.592),(.610,-.592)]
    for x,side in ((.239,-1),(.410,1)):
        lod.plate_x(x-.0045,x+.0045,cheek,"red")
        lod.box((x-.009,.606,-.752),(x+.009,.618,-.593),"blue")
        rim=[(x+side*.005,y,z) for y,z in cheek[1:7]]
        lod.lead(rim,.0039,"red",6)
        lod.tube((x-.008,.740,-.680),(x+.008,.740,-.680),.039,"blue",sides)
        lod.tube((x-.014,.740,-.680),(x+.014,.740,-.680),.025,"brass",sides)
        if close:
            for yy,zz in ((.633,-.732),(.633,-.618),(.751,-.703),(.721,-.670)):
                lod.tube((x+side*.003,yy,zz),(x+side*.009,yy,zz),.0065,"steel",6)
            for zz in (-.737,-.612):
                lod.tube((x-.018,.599,zz),(x+.017,.599,zz),.006,"steel",6)
    lever_stand(lod,sides)
    if close:
        lod.box((.452,.589,-.751),(.458,.637,-.596),"steel")
        lod.side_badge(.459,.613,-.674,.072,.019,"handwheel")
    lod.stage_until_here("build_winch")
    gas_mount(lod,sides,GAS)

    # A visible fixed feeder cable through the sled's right frame.
    cable = [
        (.177,.827,-.746),(.175,.787,-.799),(.174,.638,-.793),(.183,.592,-.754),
        (.224,.563,-.637),(.285,.473,-.525),(.272,.249,-.520),
        (.274,.085,-.554),(.281,.065,-.482),(.281,.064,.393),
        (.256,.091,.466),(.165,.362,.517),(.127,.521,.552),(.02,.594,.721),
    ]
    lod.lead(cable,.0075,"dark",6)
    if close:
        for zz in (-.412,-.170,.118,.353):
            lod.lead([(.266,.049,zz),(.272,.070,zz),(.282,.074,zz),(.291,.064,zz),(.294,.048,zz)],.0038,"brass",5)
    lod.stage_until_here("build_harpoon")


def front_cover(lod,sides):
    close=lod.resolution!=5
    detail=24 if close else 12
    # The housing is a sealed casting, with a removable folded skin and an external skid.
    lod.shell([(.439,.094,.475,.505,.007),(.47,.137,.477,.515,.008),
               (.63,.137,.488,.535,.008),(.695,.094,.511,.543,.008)],"blue")
    lod.round_cover([(.424,.584,.062,.060),(.431,.584,.087,.075),(.451,.585,.107,.085),
                     (.479,.587,.117,.091),(.644,.593,.117,.091),(.678,.598,.108,.083),
                     (.707,.605,.089,.070),(.727,.610,.064,.056)],detail,"red")
    for z,cy in ((.480,.587),(.635,.593)):
        lod.round_cover([(z-.009,cy,.116,.090),(z-.007,cy,.121,.095),
                        (z+.007,cy,.121,.095),(z+.009,cy,.116,.090)],detail,"dark")
        lod.round_cover([(z-.004,cy,.122,.096),(z+.004,cy,.122,.096)],detail,"steel")
        for sign in (-1,1):
            x=sign*.100
            lod.plate_x(x-.004,x+.004,[(cy-.108,z-.018),(cy-.065,z-.014),
                        (cy-.054,z+.015),(cy-.108,z+.019)],"blue")
            if close:
                lod.tube((x-.013,cy-.086,z),(x+.013,cy-.086,z),.005,"steel",6)
    # A raised longitudinal cover and rolled edges catch the silhouette from the driver's view.
    hood=[(.457,.044,.646,.661,.004),(.483,.051,.659,.685,.006),
          (.639,.051,.665,.691,.006),(.670,.041,.655,.678,.004)]
    lod.shell(hood,"red")
    for sign in (-1,1):
        lod.lead([(sign*.039,.657,.462),(sign*.049,.675,.484),
                  (sign*.049,.682,.637),(sign*.039,.668,.668)],.004,"red",6)
    lod.round_cover([(.703,.607,.076,.065),(.716,.610,.076,.063),(.727,.611,.056,.053),
                     (.836,.611,.050,.050),(.850,.611,.054,.054)],detail,"blue")
    lod.round_cover([(.735,.611,.056,.056),(.739,.611,.059,.059),
                     (.750,.611,.059,.059),(.755,.611,.055,.055)],detail,"brass")
    lod.round_cover([(.842,.611,.051,.051),(.850,.611,.058,.058),(.870,.611,.058,.058),
                     (.875,.611,.055,.055),(.889,.611,.055,.055)],detail,"steel")
    lod.round_cover([(.878,.611,.057,.057),(.887,.611,.067,.067),(.905,.611,.067,.067),
                     (.918,.611,.059,.059),(.921,.611,.053,.053)],detail,"dark")
    lod.tube((0,.611,.920),(0,.611,.922),.044,"grip",detail)
    lod.tube((0,.611,.922),(0,.611,.923),.016,"brass",sides)
    if close:
        lod.box((.112,.571,.496),(.122,.606,.619),"blue")
        lod.side_badge(.1225,.589,.5575,.058,.0155,"retrieval")
        for z in (.500,.615):
            for y in (.574,.603):
                lod.tube((.121,y,z),(.125,y,z),.0031,"brass",6)
        for z in (.497,.620):
            for sign in (-1,1):
                x=sign*.034
                y=.683 if z<.55 else .689
                lod.tube((x,y-.002,z),(x,y+.001,z),.006,"dark",sides)
                lod.tube((x,y,z),(x,y+.003,z),.0042,"steel",6)


def latch_frame(lod, sides):
    # The bronze fairlead stays in place behind the spring gate.
    for side in (-1,1):
        x=side*.044
        lod.lead([(side*.035,.129,.659),(x,.137,.670),(x,.165,.678),(x,.173,.682)],.008,"blue",sides)
        lod.tube((x-.006,.173,.682),(x+.006,.173,.682),.012,"steel",sides)
        lod.lead([(side*.037,.128,.669),(side*.049,.123,.690),(side*.050,.120,.705)],
                 .0055,"dark",sides)
    # A forged oval tow eye with a flattened heel around the two keeper tabs.
    ring=[(-.046,.119,.699),(-.052,.119,.707),(-.050,.117,.718),
          (-.039,.113,.733),(-.022,.109,.742),(0,.108,.745),
          (.022,.109,.742),(.039,.113,.733),(.050,.117,.718),(.052,.119,.707),
          (.046,.119,.699),(.030,.121,.695),(-.030,.121,.695),(-.046,.119,.699)]
    lod.lead(ring,.0058,"steel",sides,smooth=True)
    lod.tube((-.054,.173,.682),(.054,.173,.682),.0048,"dark",sides)
    lod.tube((-.055,.173,.682),(-.051,.173,.682),.008,"brass",sides)
    lod.tube((.051,.173,.682),(.055,.173,.682),.008,"brass",sides)
    if lod.resolution!=5:
        coil=[(.017,.164,.665),(.019,.169,.671)]
        for step in range(49):
            phase=step/48
            coil.append((.020+.015*phase,.173-.0084*cos(tau*4*phase),.682-.0084*sin(tau*4*phase)))
        coil.extend([(.036,.164,.677),(.040,.150,.672)])
        lod.lead(coil,.00175,"brass",5,smooth=True)
    else:
        lod.tube((.019,.173,.682),(.035,.173,.682),.0097,"brass",8)


def latch(lod, sides):
    # The open/close animation rotates this complete unskinned casting about local X.
    lod.tube((-.018,.173,.682),(.017,.173,.682),.0097,"dark",sides)
    lod.shell([(.678,.010,.169,.179,.003),(.687,.015,.164,.181,.004),
               (.704,.015,.149,.168,.004),(.727,.019,.124,.145,.004),
               (.738,.020,.115,.136,.0035),(.745,.017,.115,.126,.003)],"red")
    lod.shell([(.730,.015,.131,.141,.002),(.737,.016,.126,.137,.002),
               (.742,.014,.124,.130,.002)],"brass")
    if lod.resolution!=5:
        for side in (-1,1):
            lod.lead([(side*.008,.177,.688),(side*.010,.164,.703),(side*.013,.146,.718)],
                     .0022,"red",5)

def lever_stand(lod, sides):
    # A short shelf joins the inside of the tray. The upright rises behind the
    # spool and bends forward at the top to carry its own transverse pivot.
    lod.box((.155,.585,-.818),(.227,.601,-.733),"blue")
    lod.plate_x(.170,.182,[(.598,-.814),(.786,-.813),(.830,-.773),(.860,-.724),
                           (.862,-.707),(.849,-.700),(.825,-.717),(.779,-.781),(.598,-.782)],"blue")
    lod.plate_x(.158,.169,[(.598,-.815),(.660,-.810),(.604,-.764),(.598,-.761)],"steel")
    lod.turned_x([(.165,.017),(.169,.022),(.183,.022),(.187,.017)],.850,-.710,sides,"blue")
    lod.turned_x([(.183,.011),(.188,.014),(.193,.014),(.196,.010)],.850,-.710,sides,"brass")
    lod.tube((.166,.850,-.710),(.215,.850,-.710),.0075,"steel",sides)
    if lod.resolution!=5:
        for z in (-.759,-.739):
            lod.tube((.219,.613,z),(.219,.616,z),.0085,"dark",sides)
            lod.tube((.219,.616,z),(.219,.621,z),.0065,"steel",6)
        lod.tube((.162,.850,-.710),(.168,.850,-.710),.010,"steel",6)


def lever(lod, sides):
    # The pressed blade stays on the inside of the reel. Its offset top neck
    # returns to the original control knob where the survivor's fingers close.
    x=LEVER_PIVOT[0]
    lod.turned_x([(x-.009,.015),(x-.006,.020),(x+.005,.020),(x+.009,.015)],.850,-.710,sides,"steel")
    lod.plate_x(x-.005,x+.005,[(.847,-.725),(.866,-.728),(.917,-.713),(.925,-.706),
                              (.929,-.696),(.917,-.690),(.867,-.703),(.848,-.698)],"blue")
    lod.lead([(x,.919,-.705),(.224,.932,-.698),(.244,.942,-.690),
              (.274,.946,-.687),(.344,.949,-.683),(.358,.950,-.682)],.009,"steel",sides,smooth=True)
    lod.turned_x([(.338,.010),(.342,.014),(.349,.015),(.353,.011)],.949,-.682,sides,"brass")
    lod.tube((.349,.949,-.682),(.415,.957,-.676),.019,"grip",sides)
    if lod.resolution!=5:
        lod.tube((x+.008,.850,-.710),(x+.012,.850,-.710),.0095,"steel",6)
        for x in (.359,.369,.379,.389,.399):
            y=.949+(x-.349)*.121;z=-.682+(x-.349)*.091
            lod.tube((x,y,z),(x+.002,y+.00024,z+.00018),.0195,"dark",sides)


def drum(lod, sides):
    detail=20 if lod.resolution!=5 else 10
    lod.turned_x([(.259,.049),(.269,.055),(.280,.057),(.387,.057),(.400,.055),(.407,.049)],
                 .74,-.68,detail,"rope")
    if lod.resolution!=5:
        turns=12
        path=[]
        for i in range(turns*12+1):
            phase=i/(turns*12)
            path.append((.277+.110*phase,.74+.059*cos(tau*turns*phase),-.68+.059*sin(tau*turns*phase)))
        lod.lead(path,.0047,"rope",5,smooth=True)
    for x in (.26, .39):
        lod.turned_x([(x,.049),(x+.003,.070),(x+.005,.080),(x+.009,.082),(x+.013,.079)],
                     .74,-.68,detail,"red")
        lod.turned_x([(x+.003,.078),(x+.005,.083),(x+.008,.083),(x+.010,.079)],
                     .74,-.68,detail,"steel")
    lod.turned_x([(.397,.017),(.418,.021),(.424,.027),(.437,.027),(.442,.018)],
                 .74,-.68,detail,"steel")
    # Forged crank with a flattened dogleg and a freely rounded knob. Its palm contact stays at x=.48.
    lod.plate_x(.429,.441,[(.732,-.696),(.758,-.698),(.813,-.693),(.828,-.687),
                           (.829,-.674),(.816,-.672),(.757,-.673),(.738,-.663)],"brass")
    lod.turned_x([(.439,.010),(.444,.016),(.451,.018),(.462,.0165),(.497,.0155),
                  (.508,.018),(.518,.016),(.523,.010)],.82,-.68,detail,"grip")
    for x in (.446,.511):
        lod.turned_x([(x,.015),(x+.002,.018),(x+.004,.017)],.82,-.68,sides,"dark")
    if lod.resolution!=5:
        lod.turned_x([(.442,.014),(.445,.014),(.448,.010)],.74,-.68,10,"brass")
        lod.tube((.447,.74,-.68),(.451,.74,-.68),.008,"dark",6)


def encode(lod):
    buffer = BytesIO()
    lod.write(buffer)
    buffer.seek(0)
    result=read_lod(buffer)
    groups={}
    for stage,start,end in getattr(lod,"stage_ranges",[]):
        groups.setdefault(stage,[]).extend(range(start,end))
    for stage,indices in groups.items():
        result=tag_stage(result,stage,indices)
    return result


def part_lod(resolution, draw, pivot=None):
    lod = CaptureHardware(resolution)
    draw(lod, 6 if resolution == 5 else 12)
    if pivot is not None:
        lod.points = [(x-pivot[0], y-pivot[1], z-pivot[2]) for x, y, z in lod.points]
    return encode(lod)


def build_host():
    version, lods = read_model(DATA / "zed_sled.p3d")
    for index, lod in enumerate(lods):
        resolution = lod[-1]
        if resolution in (1, 5, 1100):
            lods[index] = merge_visual(lod, part_lod(resolution, fixed_hardware))
        elif abs(resolution / 1e15 - 1) < .001:
            selections = {name: (point,) for name, point in ANCHORS.items()}
            lods[index] = add_memory_selections(lod, selections)
    write_model(DATA / "zed_sled_capture.p3d", version, lods)
    return version,lods


def build():
    version,lods=build_host()
    from sled_assembly_art import build_collectibles
    build_collectibles(DATA,version,lods)
    memory = Lod(1e15)
    memory.geometry([(0, 0, 0)], [], group="mount")
    for name, draw, pivot in (("capture_lever", lever, LEVER_PIVOT), ("capture_drum", drum, DRUM_PIVOT),
                              ("capture_tow_latch", latch, LATCH_PIVOT)):
        visuals = [part_lod(resolution, draw, pivot) for resolution in (1, 5, 1100)]
        write_model(DATA / (name + ".p3d"), version, [*visuals, encode(memory)])
    for name,draw,origin,anchors in (
        ("capture_chest_yoke",yoke_art.yoke,None,{"eye":yoke_art.EYE,
         "waist_side":yoke_art.WAIST_SIDE,"waist_back":yoke_art.WAIST_BACK,
         "cheek_left":yoke_art.CHEEK_PIVOTS[-1],"cheek_right":yoke_art.CHEEK_PIVOTS[1]}),
        ("capture_waist_eye",yoke_art.waist_eye,None,{"eye":yoke_art.TRAVELER_EYE}),
        ("capture_cheek_left",lambda lod,sides:yoke_art.cheek(lod,sides,-1),yoke_art.CHEEK_PIVOTS[-1],
         {name:(.110,0,.175+yoke_art.JAW_Z) for name in ("jaw_tip","clasp_tip")}),
        ("capture_cheek_right",lambda lod,sides:yoke_art.cheek(lod,sides,1),yoke_art.CHEEK_PIVOTS[1],
         {name:(-.110,0,.175+yoke_art.JAW_Z) for name in ("jaw_tip","clasp_tip")}),
        ("capture_tow_arm",yoke_art.arm,None,{"tip":(0,0,.740)}),
        ("capture_tow_arm_end",yoke_art.arm_end,None,{"tip":(0,0,.690)})):
        sockets=Lod(1e15)
        for selection,position in {"mount":(0,0,0),**anchors}.items():
            sockets.geometry([position],[],group=selection)
        visuals=[part_lod(resolution,draw,origin) for resolution in (1,5,1100)]
        write_model(DATA/(name+".p3d"),version,[*visuals,encode(sockets)])


if __name__ == "__main__":
    import argparse
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--host-only",action="store_true",help="Only regenerate the fixed capture chassis.")
    if parser.parse_args().host_only:
        build_host()
    else:
        build()
