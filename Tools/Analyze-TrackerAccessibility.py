#!/usr/bin/env python3
"""Summarize research evidence; no value in this report grants compatibility."""
import argparse
import json
from pathlib import Path

PAGES = ('Accounts', 'Open Positions', 'Recent Logs', 'Position History')

def summarize(data):
    if data.get('schema') != 'MCST_TRACKER_ACCESSIBILITY_V1' or data.get('production_authorized') is not False:
        raise ValueError('Not a research-only report')
    pid = data['pid']
    rows = []
    for item in data.get('captures', []):
        page = item.get('stage', '')
        cap = item.get('capture', {})
        manual = str(item.get('manual_observed_rows', 'UNKNOWN'))
        try:
            count = int(manual)
            if count < 0: count = None
        except ValueError:
            count = None
        result = dict(page=page, source=cap.get('source','UNKNOWN'), pid=pid,
                      provider_rows='UNKNOWN', observed_rows=manual, actual_rows='UNKNOWN',
                      manual_header_and_sample_match=item.get('manual_header_and_sample_match','UNKNOWN'),
                      status='UNKNOWN', reason='No complete unique stable grid and confirmed selected tab',
                      production_authorized=False)
        process = cap.get('process', {})
        end = cap.get('end_process', {})
        # Never choose an arbitrary grid if the browser/Tracker could have several.
        grids = cap.get('grids', [])
        chosen = [g for g in grids if g.get('complete_candidate') is True]
        selection = cap.get('selected_tabs', [])
        aliases = {page}
        if page == 'Position History':
            aliases.add('Positions History')
        stable = (cap.get('status') == 'RESEARCH_CANDIDATES_ONLY' and
                  cap.get('production_authorized') is False and cap.get('root_matches') == 1 and
                  process.get('pid') == pid and end.get('pid') == pid and
                  process.get('start_utc') and process.get('start_utc') == end.get('start_utc') and
                  process.get('modules') == end.get('modules') and
                  cap.get('tab_selection_stable') is True and len(selection) == 1 and
                  selection[0] in aliases and selection == cap.get('selected_tabs_after', []))
        if stable and len(grids) == 1 and len(chosen) == 1:
            grid = chosen[0]
            provider_count = grid.get('provider_rows')
            result['provider_rows'] = provider_count
            if (isinstance(provider_count,int) and provider_count >= 0 and
                isinstance(grid.get('provider_columns'),int) and grid['provider_columns'] > 0 and
                grid.get('dimensions_stable') is True and grid.get('headers_stable') is True and
                grid.get('unknown_cells') == 0 and grid.get('reused_cell_ids') == 0 and grid.get('changed_cells') == 0 and
                len(grid.get('headers', [])) == grid['provider_columns'] and
                len(grid.get('samples', [])) == provider_count*grid['provider_columns']):
                if item.get('manual_header_and_sample_match') == 'N':
                    result['reason']='Observed headers or numeric samples did not match MC'
                elif count is not None and count == provider_count:
                    result['status']='COUNT_COMPARISON_CANDIDATE_ZERO' if count == 0 else 'COUNT_COMPARISON_CANDIDATE'
                    result['reason']='Provider dimensions match manual observation; actual cells/headers and coverage still need comparison'
                elif count is not None:
                    result['reason']='Provider count differs from manually observed non-empty rows'
                else:
                    result['reason']='Manual observed count missing'
        rows.append(result)
    return rows

def self_test():
    from copy import deepcopy
    process={'pid':7,'start_utc':'t','modules':[{'module':'ATOnPTracker.dll','pe_timestamp':'x'}]}
    grid=dict(complete_candidate=True,provider_rows=1,provider_columns=1,dimensions_stable=True,
              headers_stable=True,unknown_cells=0,reused_cell_ids=0,changed_cells=0,
              headers=['Quantity'],samples=[{'row':0,'column':0,'status':'READ'}])
    cap=dict(status='RESEARCH_CANDIDATES_ONLY',production_authorized=False,root_matches=1,process=process,end_process=deepcopy(process),
             selected_tabs=['Accounts'],selected_tabs_after=['Accounts'],tab_selection_stable=True,grids=[grid])
    data={'schema':'MCST_TRACKER_ACCESSIBILITY_V1','production_authorized':False,'pid':7,'captures':[{'stage':'Accounts','manual_observed_rows':'1','capture':cap}]}
    def status(value): return summarize(value)[0]['status']
    assert status(data)=='COUNT_COMPARISON_CANDIDATE'
    for key,value in [('status','UNKNOWN'),('root_matches',2),('tab_selection_stable',False),('selected_tabs',['Open Positions']),('grids',[grid,grid]),('end_process',{'pid':8,'start_utc':'t'})]:
        d=deepcopy(data); d['captures'][0]['capture'][key]=value
        assert status(d)=='UNKNOWN', key
    for key,value in [('reused_cell_ids',1),('unknown_cells',1),('changed_cells',1),('dimensions_stable',False),('headers_stable',False)]:
        d=deepcopy(data); d['captures'][0]['capture']['grids'][0][key]=value
        assert status(d)=='UNKNOWN', key
    d=deepcopy(data); d['captures'][0]['manual_observed_rows']='0'
    assert status(d)=='UNKNOWN'
    d['captures'][0]['capture']['grids'][0].update(provider_rows=0,samples=[])
    assert status(d)=='COUNT_COMPARISON_CANDIDATE_ZERO'
    assert summarize(d)[0]['actual_rows']=='UNKNOWN'
    d['captures'][0]['manual_observed_rows']='UNKNOWN'
    assert status(d)=='UNKNOWN'
    d=deepcopy(data); d['captures'][0]['manual_header_and_sample_match']='N'
    assert status(d)=='UNKNOWN'
    print('Accessibility report comparison policy: PASS (stable, zero, mismatch, ambiguous, stale/restart, partial, alias, missing)')

if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('report',nargs='?')
    parser.add_argument('--self-test',action='store_true')
    args=parser.parse_args()
    if args.self_test: self_test()
    elif args.report: print(json.dumps(summarize(json.loads(Path(args.report).read_text(encoding='utf-8-sig'))),indent=2,ensure_ascii=False))
    else: parser.error('specify a report or --self-test')
