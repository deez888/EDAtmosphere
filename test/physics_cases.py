"""Independent ideal-gas and phase checks. Run with the physics_probe executable."""
import json, math, subprocess, sys
exe=sys.argv[1]
def scan(comp, **kw):
 d={"event":"Scan","BodyName":"Test b","Radius":1000000,"SurfaceTemperature":180,
    "SurfaceGravity":1.25,"SurfacePressure":3000,"AtmosphereType":"CarbonDioxide",
    "AtmosphereComposition":[{"Name":k,"Percent":v} for k,v in comp]}
 d.update(kw); return json.dumps(d)
cases=[
 ([("CarbonDioxide",100)],{},.0440095),
 ([("Nitrogen",100)],{},.0280134),
 ([("Oxygen",100)],{},.0319988),
 ([("Methane",100)],{},.0160425),
 ([("Ammonia",100)],{},.0170305),
 ([("Water",100)],{},.0180153),
 ([("Helium",100)],{},.004002602),
 ([("Argon",100)],{},.039948),
 ([("Neon",100)],{},.0201797),
 ([("SulphurDioxide",100)],{},.064066),
 ([("Nitrogen",75),("Oxygen",25)],{},.75*.0280134+.25*.0319988),
 ([("Oxygen",25),("Nitrogen",75)],{"SurfaceGravity":9.81,"SurfaceTemperature":288,"SurfacePressure":101325},.75*.0280134+.25*.0319988),
 ([("CarbonDioxide",80),("Methane",20)],{"SurfaceGravity":.5,"SurfaceTemperature":220,"SurfacePressure":50},.8*.0440095+.2*.0160425),
]
def run(lines):
 p=subprocess.run([exe],input='\n'.join(lines)+'\n',text=True,capture_output=True,check=True)
 return [json.loads(l) for l in p.stdout.splitlines()]
lines=[scan(c,**kw) for c,kw,m in cases]
for (c,kw,m),a in zip(cases,run(lines),strict=True):
 t=kw.get("SurfaceTemperature",180);p=kw.get("SurfacePressure",3000);g=kw.get("SurfaceGravity",1.25)
 assert a['valid'] and math.isclose(a['M'],m,rel_tol=1e-8),(c,a)
 h=8.31446261815324*t/(m*g)
 for key,v in [('H',h),('rho',p*m/(8.31446261815324*t)),('column',p/g)]:
  assert math.isclose(a[key],v,rel_tol=1e-8),(key,a[key],v)
 # z=H, prescribed lapse fraction 0.6/3.5 gives T/T0=1-0.6/3.5
 ratio=1-.6/3.5
 assert math.isclose(a['T1'],t*ratio,rel_tol=1e-8)
 assert math.isclose(a['P1'],p*ratio**(3.5/.6),rel_tol=1e-8)
 assert math.isclose(a['co2'],1e5*10**(6.81228-1301.679/(180-3.494)),rel_tol=1e-8)
 assert math.isclose(a['ch4'],1e5*10**(3.9895-443.028/(110-.49)),rel_tol=1e-8)
 assert math.isclose(a['nh3'],1e5*10**(3.18757-506.713/(200-80.78)),rel_tol=1e-8)
 assert math.isclose(a['ice'],math.exp(9.550426-5723.265/250+3.53068*math.log(250)-.00728332*250),rel_tol=1e-8)
bad=run([scan([('Unknown',100)]),scan([('Nitrogen',40)]),scan([('Nitrogen',50),('Nitrogen',50)]),
         scan([('Nitrogen',100)],BodyName="Other"),'{"event":',scan([],AtmosphereType="None",SurfacePressure=0)])
assert not any(x['valid'] for x in bad) and bad[-1]['airless']
print("13 numeric cases and 6 invalid/airless cases passed")

# Shao & Lu (2000), eq. 24. Pressure changes at constant T, g and composition.
rock = {"PlanetClass":"Rocky body"}
co2 = [("CarbonDioxide",100)]
dust = run([scan(co2,SurfacePressure=p,**rock) for p in (30,3000,12000)])
for p,a in zip((30,3000,12000), dust, strict=True):
 rho = p*.0440095/(8.31446261815324*180)
 stress = .0123*(2650*1.25*1e-4 + .0003/1e-4)
 assert math.isclose(a['threshold'],math.sqrt(stress/rho),rel_tol=1e-8)
 assert math.isclose(a['dust'],max(0.,1.-stress/(rho*1.2**2)),abs_tol=1e-6)
assert dust[0]['dust']==0 < dust[1]['dust'] < dust[2]['dust'] <= 1
excluded=run([scan(co2),scan(co2,PlanetClass="Icy body"),scan(co2,BodyName="Other",**rock),
              scan(co2,Radius=1000010,**rock),scan([],**rock),scan(co2,SurfacePressure=0,**rock),
              scan([("Unknown",100)],**rock),scan(co2,SurfaceGravity=-1,**rock),
              scan(co2,AtmosphereType="None",**rock)])
assert all(a['dust']==0 for a in excluded)
assert run([scan(co2,PlanetClass="High metal content body")])[0]['dust'] > 0
print("Dust: 3 threshold cases, 9 exclusions and metal-rich terrain check passed")

# Reference saturation pressures (Pa) near 280 K over water and 250 K over ice.
def water_scan(t, p, water=50, **overrides):
    return scan([("Water",water),("Nitrogen",100-water)],
                **({"SurfaceTemperature":t,"SurfacePressure":p}|overrides))

wet, icy, marginal, dry, thin, hot, cold, unknown, missing, wrong = run([
    water_scan(280,2000), water_scan(250,160), water_scan(280,1800),
    water_scan(280,2000,1), water_scan(280,500,100), water_scan(304,50000),
    water_scan(110,5000), water_scan(280,2000,AtmosphereType="None"),
    scan([],SurfaceTemperature=280),water_scan(280,2000,Radius=1000010),
])
assert math.isclose(wet["water_pa"],1000) and wet["rain"] and math.isclose(wet["particles"],.15,abs_tol=1e-6)
assert math.isclose(wet["fall"],3.99724,abs_tol=1e-5)
assert not icy["rain"] and math.isclose(icy["water_pa"],80.) and icy["particles"] > .14
assert 0 < marginal["particles"] < wet["particles"]
assert all(a["particles"]==0 for a in (dry,thin,cold,unknown,missing,wrong))
assert hot["rain"] and hot["particles"]>0
around_triple=run([water_scan(t,2000) for t in (273.159,273.16)])
assert not around_triple[0]["rain"] and around_triple[1]["rain"]
assert all(a["particles"] > .14 for a in around_triple)
print("Water precipitation: 12 phase, humidity and invalid-input cases passed")
for temp,expected in [(273.16,611.657),(300,3536.8),(310,6231.2),(373.15,101418.)]:
    result=run([water_scan(temp,220000)])[0]
    assert math.isclose(result["sat_pa"],expected,rel_tol=.0005),(temp,result)
wet310,dry310,too_hot=run([water_scan(310,7000,95),water_scan(310,4000,95),water_scan(374,300000)])
assert wet310["particles"]>0 and dry310["particles"]==too_hot["particles"]==0
print("Water: four saturation references and three warm-atmosphere checks passed")

storm, dry_cloud, hot_cloud, cold_cloud, vacuum, invalid, ref = run([
    water_scan(280,2000), water_scan(280,2000,.001), water_scan(340,2000),
    water_scan(240,2000), water_scan(280,0,AtmosphereType="None"),
    water_scan(280,2000,Radius=1000010), water_scan(253.15,500)])
assert storm['mixed']>.9 and storm['lower']>.5 and 0<=storm['upper']<=1.00001
assert all(v['mixed']==0 for v in [dry_cloud,hot_cloud,cold_cloud,vacuum,invalid])
assert math.isclose(ref["liquid"],125.5,rel_tol=.003)
assert dry_cloud["lower"]<storm["lower"]
print("Cloud layers: saturation, wet, dry, temperature limits, airless and wrong-body checks passed")
