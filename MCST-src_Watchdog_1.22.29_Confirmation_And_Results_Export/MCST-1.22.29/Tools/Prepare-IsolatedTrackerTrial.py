"""Prepare an opt-in, bounded Tracker test on a disposable offline Windows VM only.
Never run on a live trading host. Does not launch MultiCharts or authorize production.
"""
import argparse, pathlib, runpy, hashlib, configparser
inspect = runpy.run_path(str(pathlib.Path(__file__).with_name('Inspect-CurrentTrackerGetter.py')))['inspect']

def profile(code):
    return {'enabled':'true','name':'ISOLATED TEST ONLY - current MC17 getter','mode':'isolated_trial',
            'atonptracker_pe_timestamp':str(0x6B0349D7),'atonptracker_image_size':'3354624',
            'tracker_tabview_vtable_rva':str(0x1E8510),'tracker_accounts_page_offset':str(0x58),
            'tracker_open_positions_page_offset':str(0x68),'tracker_logs_page_offset':str(0x80),
            'tracker_grid_member_offset':str(0x118),'tracker_rows_offset_1':str(0xD20),
            'tracker_rows_offset_2':str(0xD24),'tracker_gettext_slot':'60',
            'tracker_flexgrid_vtable_rva':str(0x20F8A8),'tracker_gettext_rva':str(0x13EE40),
            'required_getter_code':code.hex().upper()}

def main():
    p=argparse.ArgumentParser(description=__doc__); p.add_argument('dll',type=pathlib.Path); p.add_argument('--ini',required=True,type=pathlib.Path); p.add_argument('--confirm-offline-vm',action='store_true'); p.add_argument('--loaded-base',type=lambda x:int(x,0)); a=p.parse_args()
    if not a.confirm_offline_vm: p.error('Explicit offline VM confirmation required')
    if a.ini.name.lower()!='mcst-compatibility.ini': p.error('Expected MCST-Compatibility.ini in isolated bridge folder')
    code=inspect(a.dll.read_bytes(),a.loaded_base); cfg=configparser.ConfigParser(interpolation=None); cfg['Profile.IsolatedCurrentTrackerTrial']=profile(code)
    # Never overwrite a compatibility database or copy a trial into production.
    with a.ini.open('x',encoding='utf-16') as f: cfg.write(f)
    print('Created isolated trial only; SHA256:',hashlib.sha256(code).hexdigest())
    print('Start MultiCharts from a PowerShell session with MCST_ISOLATED_TRACKER_TEST=NO_LIVE_TRADING_TEST_VM. Never use this environment on a live host.')
if __name__=='__main__': main()
