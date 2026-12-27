#!/usr/bin/env python3
"""Offline only: inspect a user-exported MC tracker text snapshot.

Never authorizes live order coverage, actual positions, fresh logs, or P/L.
Reads only the specified export, preserves duplicate evidence, does not alter it.
"""
import argparse
import collections
import csv
import datetime as dt
import hashlib
import io
import json
import re
from pathlib import Path
from decimal import Decimal, InvalidOperation

LOG_HEADERS = ('Date/Time','Category','Instrument','Profile','Strategy','Message')
ORDER_HEADERS = ('Generated','Filled/Canceled','Instrument','Resolution','Order Name','Type','Category','Action','Quantity','Qty Filled','Qty Left','State','Stop','Limit','Filled','TIF','Profile','Account','Broker Order ID','OCO ID','Strategy Name','Workspace')
NUMERIC = ('Quantity','Qty Filled','Qty Left','Stop','Limit','Filled')
PLACEHOLDERS = {'','0','-','n/a','na','null'}
ORDER_IDENTITY_CANDIDATE = ('Profile','Account','Broker Order ID','Instrument','Generated')
MAX_BYTES = 64 * 1024 * 1024
MAX_ROWS = 100000

def decode(raw):
    if raw.startswith((b'\xff\xfe',b'\xfe\xff')): return raw.decode('utf-16','strict'), 'utf-16'
    return raw.decode('utf-8-sig','strict'),'utf-8-sig' if raw.startswith(b'\xef\xbb\xbf') else 'utf-8'

def timestamp(raw, kind):
    s=raw.strip()
    if not s: return None
    fmt='%d/%m/%Y %H.%M.%S' if kind=='logs' else '%d/%m/%Y %H:%M:%S.%f'
    return dt.datetime.strptime(s,fmt)

def raw_number(s):
    s=s.strip()
    if not s: return None
    if not re.fullmatch(r'[-+]?\d+(?:[.,]\d+)?',s): raise ValueError('unsupported numeric format')
    try: q=Decimal(s.replace(',','.'))
    except InvalidOperation as e: raise ValueError('invalid numeric field') from e
    if not q.is_finite(): raise ValueError('nonfinite number')
    return q

def inspect(raw):
    if not raw or len(raw)>MAX_BYTES: raise ValueError('empty or oversized export')
    decoded,encoding=decode(raw)
    if not decoded.endswith('\n'): raise ValueError('missing final newline: potentially truncated export')
    r=csv.reader(io.StringIO(decoded,newline=''),delimiter='\t',strict=True)
    headers=tuple(next(r))
    if headers==LOG_HEADERS: kind='logs'
    elif headers==ORDER_HEADERS: kind='orders'
    else: raise ValueError('unknown/missing/changed headers; no schema guessed')
    rows=[]
    for i,rec in enumerate(r,2):
        if i>MAX_ROWS+1 or len(rec)!=len(headers) or any(len(v)>65536 for v in rec):
            raise ValueError(f'row {i}: invalid field count/limit')
        rows.append(dict(zip(headers,rec)))
    times=[]
    finished=[]
    for i,row in enumerate(rows,2):
        try:
            t=timestamp(row['Date/Time' if kind=='logs' else 'Generated'],kind)
            if t is None: raise ValueError('missing generated timestamp')
            times.append(t)
            if kind=='orders':
                f=timestamp(row['Filled/Canceled'],kind)
                if f is not None: finished.append(f)
                for k in NUMERIC: raw_number(row[k])
        except ValueError as e: raise ValueError(f'row {i}: timestamp/numeric validation failed') from e
    full=collections.Counter(tuple(row[h] for h in headers) for row in rows)
    # No record is removed: exact duplicates may represent separate events in the same second.
    output={'schema':'MCST_TRACKER_EXPORT_RESEARCH_V1','kind':kind,'encoding':encoding,
        'sha256':hashlib.sha256(raw).hexdigest(),'bytes':len(raw),'headers':headers,'raw_rows':len(rows),
        'exact_duplicate_rows':sum(v-1 for v in full.values()),
        'first_event_local_time':min(times).isoformat() if times else None,
        'last_event_local_time':max(times).isoformat() if times else None,
        'time_zone':'UNVERIFIED','snapshot_capture_time':'UNVERIFIED','filters':'UNVERIFIED',
        'coverage':'UNKNOWN','actual_current_rows':'UNKNOWN','live_orders':'UNKNOWN',
        'realized_pl':'UNKNOWN','production_authorized':False}
    if kind=='logs':
        output['categories']=dict(collections.Counter(row['Category'] for row in rows))
        output['display_limit_possible']=len(rows)>=10000
    else:
        ids=collections.Counter(tuple(row[h].strip() for h in ('Profile','Account','Broker Order ID')) for row in rows)
        candidate=collections.Counter(tuple(row[h].strip() for h in ORDER_IDENTITY_CANDIDATE) for row in rows)
        output.update(states=dict(collections.Counter(row['State'] for row in rows)),
            order_id_placeholder_rows=sum(row['Broker Order ID'].strip().lower() in PLACEHOLDERS for row in rows),
            repeated_broker_scoped_id_rows=sum(v-1 for v in ids.values()),
            observed_identity_candidate_collisions=sum(v-1 for v in candidate.values()),
            last_filled_cancelled_local_time=max(finished).isoformat() if finished else None,
            order_identity_status='CANDIDATE_ONLY')
    return output

def self_test():
    def blob(header,rows,enc='utf-16'):
        f=io.StringIO(newline='');w=csv.writer(f,delimiter='\t',lineterminator='\r\n')
        w.writerow(header);w.writerows(rows);return f.getvalue().encode(enc)
    log=['24/12/2026 18.00.36','Error','TEST','Paper','Probe','quoted\ttext']
    d=inspect(blob(LOG_HEADERS,[log,log]))
    assert d['raw_rows']==2 and d['exact_duplicate_rows']==1 and d['live_orders']=='UNKNOWN'
    order={k:'' for k in ORDER_HEADERS};order.update({'Generated':'24/12/2026 18:00:35.972','Instrument':'TEST','Quantity':'1','State':'Rejected','Profile':'P','Account':'TEST','Broker Order ID':'-'})
    a=[order[k] for k in ORDER_HEADERS]
    order['Generated']='24/12/2026 18:00:36.001';order['Stop']='1,25';b=[order[k] for k in ORDER_HEADERS]
    d=inspect(blob(ORDER_HEADERS,[a,b]))
    assert d['order_id_placeholder_rows']==2 and d['repeated_broker_scoped_id_rows']==1 and d['observed_identity_candidate_collisions']==0
    assert d['production_authorized'] is False and d['realized_pl']=='UNKNOWN'
    for invalid in [blob(LOG_HEADERS,[log[:-1]]),blob(ORDER_HEADERS,[[*a[:-1]]]),blob(LOG_HEADERS,[])[:-2],blob(('Unrecognized',),[])]:
        try: inspect(invalid)
        except (ValueError,UnicodeError,csv.Error,StopIteration): pass
        else: raise AssertionError('unsafe export accepted')
    assert raw_number('123,45')==Decimal('123.45') and raw_number('') is None
    print('Export inspector self-test PASS: UTF-16, quoted tabs, duplicate retention, IDs, numeric locales, incomplete/unknown schemas, research-only.')

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('file',nargs='?');p.add_argument('--self-test',action='store_true');args=p.parse_args()
    if args.self_test: self_test()
    elif args.file:
        path=Path(args.file)
        if path.stat().st_size>MAX_BYTES: raise ValueError('oversized export')
        print(json.dumps(inspect(path.read_bytes()),indent=2,ensure_ascii=False))
    else:p.error('file or --self-test required')
