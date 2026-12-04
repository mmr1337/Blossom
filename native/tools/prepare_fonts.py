"""Build the bundled, licensed UI font instances as Win32 resources."""
from pathlib import Path
import urllib.request, urllib.parse, time
from fontTools.ttLib import TTFont
from fontTools.varLib.instancer import instantiateVariableFont
from fontTools import subset
ROOT=Path(__file__).resolve().parents[1]
OUT=ROOT/"generated"
OUT.mkdir(exist_ok=True)
PIN="ea38d571f5afd617cab890d5e86377c75ced3e99"
BASE="https://raw.githubusercontent.com/google/fonts/"+PIN+"/"
ADOBE="https://raw.githubusercontent.com/adobe-fonts/source-sans/2.045R-ro%2F1.095R-it/"
weights=[400,500,600,700]
variable={0:("ofl/inter","Inter[opsz,wght].ttf"),2:("ofl/roboto","Roboto[wdth,wght].ttf"),3:("ofl/montserrat","Montserrat[wght].ttf"),6:("ofl/nunito","Nunito[wght].ttf"),7:("ofl/arimo","Arimo[wght].ttf")}
def fetch(url):
    for attempt in range(3):
        try:
            request=urllib.request.Request(url,headers={"User-Agent":"Blossom-UI-build"})
            with urllib.request.urlopen(request,timeout=60) as res:return res.read()
        except Exception:
            if attempt==2:raise
            time.sleep(2**attempt)
def download(path):
    return fetch(BASE+urllib.parse.quote(path,safe="/"))
import io
resources=[]
licenses=[]
def record(id,data):
    name=f"font_{id}.ttf"
    (OUT/name).write_bytes(data)
    resources.append(f'{id} RCDATA "{(OUT/name).as_posix()}"')
def make_instance(raw,weight,id):
    f=TTFont(io.BytesIO(raw))
    coords={a.axisTag:a.defaultValue for a in f["fvar"].axes}
    coords["wght"]=weight
    if "opsz" in coords:
        ax=next(a for a in f["fvar"].axes if a.axisTag=="opsz")
        coords["opsz"]=max(ax.minValue,min(ax.maxValue,14))
    instantiateVariableFont(f,coords,inplace=True)
    # Derivative instance names avoid reserved font names in redistributed OFL assets.
    name=f"Blossom UI {id}"
    for rec in f["name"].names:
        if rec.nameID in (1,3,4,6,16,18,21,25):
            rec.string=(name.replace(" ","-") if rec.nameID==6 else name).encode(rec.getEncoding(),errors="replace")
    o=subset.Options()
    o.hinting=True
    o.name_IDs=["*"]
    sub=subset.Subsetter(options=o)
    sub.populate(unicodes=set(range(0x20,0x250))|set(range(0x400,0x530))|set(range(0x2000,0x2070))|set(range(0x2190,0x219a)))
    sub.subset(f)
    b=io.BytesIO();f.save(b);return b.getvalue()
for fi,(folder,filename) in variable.items():
    raw=download(folder+"/"+filename)
    licenses.append(folder+"\n"+download(folder+"/OFL.txt").decode("utf-8-sig"))
    for wi,weight in enumerate(weights):
        id=1000+fi*4+wi;record(id,make_instance(raw,weight,id))
licenses.append("Source Sans Pro\n"+fetch(ADOBE+"LICENSE.txt").decode("utf-8-sig"))
for wi,variant in enumerate(["Regular","Semibold","Semibold","Bold"]):
    record(1016+wi,fetch(ADOBE+"TTF/SourceSansPro-"+variant+".ttf"))
licenses.append("Ubuntu\n"+download("ufl/ubuntu/UFL.txt").decode("utf-8-sig"))
for wi,variant in enumerate(["Regular","Medium","Medium","Bold"]):
    record(1020+wi,download("ufl/ubuntu/Ubuntu-"+variant+".ttf"))
# Molto provides the actual glyph outlines; use pinned shards and verified names.
import json
MOLTO_PIN="88a6ac2ff9cf5143af2e0513981dee9f82fbd4e4"
MOLTO_BASE="https://raw.githubusercontent.com/notpoiu/Molto/"+MOLTO_PIN+"/site/fonts/phosphor/"
ICON_MAP=[["target","target-fill",2,59631],["bullet","crosshair-simple-fill",5,60102],["smile","smiley-fill",4,59599],["globe","globe-hemisphere-west-fill",5,60264],["bomb","bomb-fill",2,59897],["file","file-text-fill",6,60127],["gear","gear-six-fill",3,60297],["robot","robot-fill",3,59558],["wrench","wrench-fill",6,60713],["cube","cube-fill",3,59187],["search","magnifying-glass-bold",2,60300],["user","user-fill",2,60660],["key","key-fill",1,59290],["grip","dots-six-vertical-fill",5,60138],["check","check-bold",5,60039],["layout","squares-four-fill",1,60681],["reset","arrow-counter-clockwise-bold",4,59864],["close","x-bold",5,60766]]
for shard in range(1,7):
    selected=[(name,cp) for role,name,sh,cp in ICON_MAP if sh==shard]
    mapping=json.loads(fetch(MOLTO_BASE+f"phosphor-{shard}.codepoints.json"))["icons"]
    for name,cp in selected:
        assert mapping[name]==cp,(name,cp)
    font=TTFont(io.BytesIO(fetch(MOLTO_BASE+f"phosphor-{shard}.ttf")))
    cmap=font.getBestCmap()
    assert all(cp in cmap for name,cp in selected)
    options=subset.Options()
    options.name_IDs=["*"]
    sub=subset.Subsetter(options=options)
    sub.populate(unicodes={cp for name,cp in selected})
    sub.subset(font)
    b=io.BytesIO()
    font.save(b)
    record(2000+shard,b.getvalue())
licenses.append("Icons: Phosphor via Molto, https://molto.pages.dev/ ; https://github.com/notpoiu/Molto/tree/"+MOLTO_PIN+"\n"+fetch("https://raw.githubusercontent.com/phosphor-icons/core/main/LICENSE").decode("utf-8-sig"))
print(f"Verified and embedded {len(ICON_MAP)} Molto Phosphor glyphs.")
# Exact Solar logo requested by the user: moon-bold, shard 5.
SOLAR_BASE="https://raw.githubusercontent.com/notpoiu/Molto/"+MOLTO_PIN+"/site/fonts/solar/"
moon_cp=json.loads(fetch(SOLAR_BASE+"solar-5.codepoints.json"))["icons"]["moon-bold"]
assert moon_cp==58636
moon_font=TTFont(io.BytesIO(fetch(SOLAR_BASE+"solar-5.ttf")))
assert moon_cp in moon_font.getBestCmap()
moon_options=subset.Options()
moon_options.name_IDs=["*"]
moon_sub=subset.Subsetter(options=moon_options)
moon_sub.populate(unicodes={moon_cp})
moon_sub.subset(moon_font)
moon_bytes=io.BytesIO()
moon_font.save(moon_bytes)
record(2007,moon_bytes.getvalue())
licenses.append("Solar moon-bold by 480 Design; via Molto, https://molto.pages.dev/icons/#solar/moon-bold?q=moon ; CC BY 4.0, https://creativecommons.org/licenses/by/4.0/ . Subset to one glyph and rendered in the UI accent color.")
print("Verified and embedded exact Solar moon-bold glyph U+%04X"%moon_cp)
(OUT/"FONT-LICENSES.txt").write_text("\n\n".join(licenses),encoding="utf-8")
resources.append(f'1999 RCDATA "{(OUT/"FONT-LICENSES.txt").as_posix()}"')
(OUT/"fonts.rc").write_text("\n".join(resources)+"\n",encoding="ascii")
assert len(resources)==36
print(f"Prepared {len(resources)-1} embedded text/icon font resources and license resource.")
