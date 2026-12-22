#!/usr/bin/env python3
"""Opt-in application-only update via both ESP-Iris USB interfaces."""
import argparse, asyncio, base64, contextlib, hashlib, json, os, re, secrets, sys, time, zipfile
from pathlib import Path
from verify import verify
game=Path(__file__).resolve().parents[1]
sdk=Path(os.getenv('RAIN_SDK',Path.home()/'esp/mosaico'))
sys.path.insert(0,str(sdk/'vendor/ESP-Iris/components/esp_iris/tools'))
from serial.tools.list_ports import comports
from serial import SerialException
from iris_gateway.session import DeviceSession
from iris_gateway.link import SerialLink
from iris_gateway.service_profiles import ENTER_RECOVERY_METHOD_ID,RECOVERY_SERVICE_ID
from iris_gateway.ota_validation import _validate_ota_identity
def require(condition,reason):
    if not condition:raise RuntimeError(reason)
def endpoints(serial):
    ports=sorted(p.device for p in comports() if (p.vid,p.pid)==(0x303a,0x4002) and p.serial_number==serial)
    return ports if len(ports)==2 and ports[0].endswith('1') and ports[1].endswith('3') else []
async def ready(s):pass
class Readings:
    def __init__(self):
        self.frames=[]
        self.error=False
        self.buffer=''
    async def event(self,event):
        if event.get('kind')!='console_raw':return
        self.buffer+=base64.b64decode(event['data_base64']).decode('utf8','replace')
        rows=self.buffer.split('\n')
        self.buffer=rows.pop()[-512:]
        for row in rows:
            if 'rainspire:' not in row or len(row)>300:continue
            print(row.strip(),flush=True)
            m=re.search(r'frames=(\d+) elapsed_ms=(\d+)',row)
            if m and int(m[2])>=3500:
                self.frames.append(1000*int(m[1])/int(m[2]))
                print('Measured %.2f FPS'%self.frames[-1],flush=True)
            if any(x in row for x in ['Display or input error','Panel drain:','Panel stripe ','Panel startup:']):self.error=True
@contextlib.asynccontextmanager
async def connection(serial,timeout=35):
    until=time.monotonic()+timeout
    readings=Readings()
    last=''
    while time.monotonic()<until:
        ports=endpoints(serial)
        if not ports:
            await asyncio.sleep(.32);continue
        owner=secrets.token_bytes(16);sessions=[];tasks=[]
        try:
            try:
                for port in ports:
                    link=await SerialLink.open(port,console=port.endswith('1'),assert_dtr=True)
                    s=DeviceSession(link,ready,readings.event,owner_id=owner)
                    sessions.append(s);tasks.append(asyncio.create_task(s.run()))
                await asyncio.gather(*(s.wait_ready(5) for s in sessions))
            except (TimeoutError,asyncio.TimeoutError,ConnectionError,OSError,SerialException) as error:
                last=type(error).__name__;await asyncio.sleep(.4);continue
            ctl,data=sessions
            require(ctl.info.device_id==data.info.device_id and ctl.info.boot_id==data.info.boot_id,'Control/data identity mismatch')
            ctl.data_session=data
            yield ctl,readings
            return
        finally:
            for s in reversed(sessions):
                with contextlib.suppress(Exception):await s.close()
            for task in tasks:task.cancel()
            await asyncio.gather(*tasks,return_exceptions=True)
    raise TimeoutError('No matching board on both USB endpoints. '+last)
def target(v):
    require(v['board_id']=='esp-mosaico' and v['chip_target']=='esp32s31' and v['product_contract']=='esp-mosaico/v2' and v['recovery_abi']==2,'Wrong board or product contract')
    print('USB',v['project_name'],v['app_version'],v['firmware_mode'],flush=True)
async def run(args):
    folder=game/'out/device'
    bundle=folder/'rainspire.irisfw';binary=folder/'rainspire.bin'
    verify(bundle,binary,game/'assets/rain.bin')
    image=binary.read_bytes()
    ident={'project_name':'rainspire','version':image[48:80].rstrip(b'\0').decode(),'elf_sha256':image[176:208].hex()}
    with zipfile.ZipFile(bundle) as z:layout=json.loads(z.read('manifest.json'))['target_layout_sha256']
    last=-1
    async def progress(x):
        nonlocal last
        pct=x.get('progress_permille',0)//100
        if pct!=last:
            print(x.get('stage'),x.get('partition'),pct*10,'%',flush=True);last=pct
    async def check(s,readings,v):
        require(v['firmware_mode']=='normal' and v['app_version']==ident['version'],'Wrong application mode or version')
        _validate_ota_identity(v,ident,'elf_sha256')
        print('ELF matches. Collecting display timings.',flush=True)
        await asyncio.sleep(args.seconds)
        end=await s.status()
        require(v['boot_id']==end['boot_id'] and end['uptime_us']>v['uptime_us'] and not end['crash_loop_triggered'],'Boot did not stay healthy')
        require(not readings.error and readings.frames,'No continuous display evidence. Check USB console.')
        print('PASS stable boot, %d intervals, %.2f FPS, crashes=%d'%(len(readings.frames),sum(readings.frames)/len(readings.frames),end['crash_count']))
    print('Waiting for the selected ESP-Mosaico',flush=True)
    async with connection(args.serial,args.wait) as (s,readings):
        v=await s.status();target(v);uid=s.info.device_id
        if not args.install:
            if v['project_name']=='rainspire':await check(s,readings,v)
            return
        require((await s.system_update_inventory())['partition_table_sha256']==layout,'Partition layout differs. No write.')
        if v['firmware_mode']=='normal':
            require(v['project_name']=='rainspire','Use the board menu to enter Vibe Mode first for an unrelated application')
            if v['firmware_sha256']==ident['elf_sha256'] and not args.reinstall:
                await check(s,readings,v);return
            print('Using the running game to request Vibe Mode',flush=True)
            await s.rpc(RECOVERY_SERVICE_ID,ENTER_RECOVERY_METHOD_ID,b'',deadline_ms=2000)
    if v['firmware_mode']=='normal':await asyncio.sleep(2.6)
    async with connection(args.serial,50) as (s,readings):
        v=await s.status();target(v)
        require(s.info.device_id==uid and v['firmware_mode']=='recovery','Vibe Mode unavailable. No write.')
        require(tuple(map(int,v['app_version'].split('.')))>=(0,3,0),'Recovery version unsupported')
        require(not (await s.ota_status())['active'],'Existing update active')
        require((await s.system_update_inventory())['partition_table_sha256']==layout,'Partition layout differs. No write.')
        tx=await s.ota_update(image,expected_sha256=hashlib.sha256(image).digest(),project_name='rainspire',version=ident['version'],timeout=32,progress_callback=progress)
        require(tx['partition']=='main_app' and tx['bytes']==len(image),'Unexpected OTA target')
        print('Application transfer confirmed',len(image),'bytes',flush=True)
    await asyncio.sleep(2.2)
    async with connection(args.serial,55) as (s,readings):
        v=await s.status();target(v)
        require(s.info.device_id==uid,'Unexpected USB identity after reboot')
        await check(s,readings,v)
if __name__=='__main__':
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--serial',required=True)
    ap.add_argument('--wait',type=int,default=15)
    ap.add_argument('--seconds',type=int,default=18)
    ap.add_argument('--install',action='store_true')
    ap.add_argument('--reinstall',action='store_true',help='Allow reapplying the identical image with --install')
    asyncio.run(run(ap.parse_args()))
