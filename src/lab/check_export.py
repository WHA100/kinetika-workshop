"""Validate a fresh or archived experiment using only the Python standard library."""
from pathlib import Path
import csv, gzip, json, math, sys, tempfile, subprocess, shutil

def check(ok, why):
    if not ok:
        raise RuntimeError(why)

def inspect(root):
    def read(name):
        return json.loads((root/name).read_text())
    def table(name):
        with (root/name).open() as fp:
            return list(csv.DictReader(fp))
    info,case=read('solver.json'),read('crash.json')
    check(read('result.json')['pass'] and case['pass'] and case['complete'], 'invalid run')
    if (root/'systems.csv').exists():
        rows=table('systems.csv')
        fields={'frame','sim_s','electrical_enabled','fluid_enabled','generated_kW','delivered_kW','charge_kW','discharge_kW','battery_kWh','fuel_L','leaked_L','consumed_L','ballast_L','flood_fraction','gas_loss_fraction'}
        extra={'hydraulics_enabled','pressure_MPa','flow_Lmin','hydraulic_L','hydraulic_kW'}
        pneumatic={'pneumatics_enabled','air_pressure_MPa','free_air_L','compressor_kW'}
        thermal={'thermal_enabled','coolant_C','radiator_C','transferred_J','rejected_J'}
        check(rows and set(rows[0]) in (fields,fields|extra,fields|extra|pneumatic,fields|extra|pneumatic|thermal),'systems columns')
        for i,row in enumerate(rows):
            check(int(row['frame'])==i,'systems frame')
            check(all(math.isfinite(float(v)) for v in row.values() if v!=''),'systems non-finite')
            check(0<=float(row['flood_fraction'])<=1 and 0<=float(row['gas_loss_fraction'])<=1,'systems fractions')
        parts=table('systems_parts.csv')
        part_fields={'frame','sim_s','kind','part_id','temperature_C','energy_kWh','volume_L','available_kW'}
        for row in parts:
            check(set(row) in (part_fields,part_fields|{'remaining_stiffness'}),'systems parts columns')
            check(0<=int(row['frame'])<len(rows),'systems part frame')
            numeric=('sim_s','part_id','temperature_C','energy_kWh','volume_L','available_kW','remaining_stiffness')
            check(all(math.isfinite(float(row[k])) for k in numeric if row.get(k,'')), 'systems parts non-finite')
            if row['kind']=='heated_part':
                check(row['temperature_C'] and 0<float(row['remaining_stiffness'])<=1,'heated part values')
    if (root/'fatigue.csv').exists():
        for row in table('fatigue.csv'):
            check(set(row)=={'frame','sim_s','kind','id','max_damage','max_half_cycles'},'fatigue columns')
            check(row['kind'] in ('part','frame'),'fatigue kind')
            check(all(math.isfinite(float(row[k])) for k in ('frame','sim_s','id','max_damage','max_half_cycles')),'fatigue non-finite')
            check(0<=float(row['max_damage'])<=1 and int(row['max_half_cycles'])>=0,'fatigue range')
    trace=table('timeline.csv')
    if (root/'systems.csv').exists(): check(len(rows)==len(trace),'systems frame count')
    check(len(trace)==case['frames'] and case['frames']>96, 'missing clock samples')
    check(all(int(row['pass']) for row in table('reference.csv')), 'regression')
    check((root/'source/src/physics/physics.hpp').is_file(), 'source missing')
    check((root/'report.html').stat().st_size>10000, 'empty report')
    check((root/'crash.mp4').stat().st_size>1000,'empty movie')
    for i,r in enumerate(trace):
        check(all(math.isfinite(float(x)) for x in r.values()), 'non-finite sample')
        check(int(r['frame'])==i and abs(float(r['sim_s'])-i/120)<1e-6 and abs(float(r['video_s'])-i/30)<1e-6,'frame clock mismatch')
    check([i for i,r in enumerate(trace) if int(r['contact'])]==[case['first_contact']], 'contact mismatch')
    for name,key in [('nodes','nodes'),('bonds','initial_bonds')]:
        counts=[0]*len(trace)
        with gzip.open(root/(name+'.csv.gz'),'rb') as stream:
            next(stream)
            for record in stream:
                frame=int(record.split(b',',1)[0])
                counts[frame]+=1
        check(all(n==info[key] for n in counts),'bad row count in '+name)
    if shutil.which('ffprobe'):
        line=subprocess.check_output(['ffprobe','-v','error','-select_streams','v:0','-show_entries','stream=nb_frames,avg_frame_rate','-of','json',str(root/'crash.mp4')])
        stream=json.loads(line)['streams'][0]
        check(int(stream['nb_frames'])==len(trace) and stream['avg_frame_rate']=='30/1','MP4 clock mismatch')
    print('OK',len(trace),'frames,',info['nodes'],'nodes,',info['initial_bonds'],'bonds')

if __name__=='__main__':
    source=Path(sys.argv[1]).resolve()
    if source.is_dir():
        inspect(source)
    else:
        with tempfile.TemporaryDirectory(prefix='KinetikaLab-') as tmp:
            out=Path(tmp)/'run'
            subprocess.run([str(source),'--lab',str(out),'24','140','0'],check=True)
            inspect(out)
            original=(out/'result.json').read_bytes()
            check(subprocess.call([str(source),'--reference',str(out)])!=0,'overwrote a previous test')
            check(original==(out/'result.json').read_bytes(),'previous result changed')
