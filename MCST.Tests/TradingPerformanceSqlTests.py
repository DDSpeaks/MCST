"""Execute the production SQL statements against real SQLite, without Windows UI."""
from pathlib import Path
import re, sqlite3
source=(Path(__file__).parents[1]/'MCST.Watchdog/TradingPerformance.cpp').read_text()
schemas=re.findall(r' sql\("(CREATE TABLE[^"\n]+)"\);',source)
statements=re.findall(r'db\.insert\("([^"\n]+)"',source)
db=sqlite3.connect(':memory:');db.executescript(schemas[0])
for index_sql in re.findall(r' sql\("(CREATE INDEX[^"\n]+)"\);',source):db.execute(index_sql)
first=('Saxo','A1','2026-10','2026-10-01 12:00','EUR 1000','EUR 1001','old')
db.execute('INSERT INTO monthly VALUES(?,?,?,?,?,?,?)',first)
db.executescript(next(s for s in schemas if "monthly_latest" in s))
assert db.execute('SELECT * FROM monthly_latest').fetchone()==first
monthly_insert=next(s for s in statements if s.startswith('INSERT OR IGNORE INTO monthly VALUES'))
latest_insert=next(s for s in statements if s.startswith('INSERT OR IGNORE INTO monthly_latest'))
latest_update=next(s for s in statements if s.startswith('UPDATE monthly_latest'))
row=('Saxo','A1','2026-11','2026-11-01 12:00','EUR 1100','EUR 1101','new')
for sql in (monthly_insert,latest_insert):db.execute(sql,row)
last=('Saxo','A1','2026-11','2026-11-30 12:00','EUR 1200','EUR 1201','changed')
db.execute(latest_update,(last[3],last[4],last[5],last[6],last[0],last[1],last[2],last[6],last[3][:10]))
assert db.execute("SELECT balance FROM monthly WHERE month='2026-11'").fetchone()[0]=='EUR 1100'
assert db.execute("SELECT balance FROM monthly_latest WHERE month='2026-11'").fetchone()[0]=='EUR 1200'
unchanged=('2026-11-30 13:00',last[4],last[5],last[6],last[0],last[1],last[2],last[6],'2026-11-30')
before=db.total_changes;db.execute(latest_update,unchanged);assert db.total_changes==before
history_insert=next(s for s in statements if s.startswith('INSERT OR IGNORE INTO history'))
trade=('Saxo','A1','2026-11-30','30/11/2026 12:00','AAOI','Long','1','10.00','USD 0.10','1')
for _ in range(2):
 for occurrence in ('1','2'):db.execute(history_insert,trade[:-1]+(occurrence,))
assert db.execute('SELECT count(*) FROM history').fetchone()[0]==2
# The migration is repeatable and must not overwrite last saved balances.
db.executescript(next(s for s in schemas if "monthly_latest" in s));assert db.execute("SELECT balance FROM monthly_latest WHERE month='2026-11'").fetchone()[0]=='EUR 1200'
db.commit();db.execute('BEGIN IMMEDIATE')
draft=('Saxo','A1','2026-12','2026-12-01 12:00','EUR 0','EUR 0','draft')
db.execute(monthly_insert,draft);db.rollback()
assert db.execute("SELECT count(*) FROM monthly WHERE month='2026-12'").fetchone()[0]==0
history_query=next(q for q in re.findall(r'db\.query\("(SELECT profile,account,day,[^"\n]+)"',source) if 'WHERE day>=? AND day<=?' in q and 'OR' in q)
assert len(db.execute(history_query,('2026-11-01','2026-11-30','A1','A1','Saxo','Saxo')).fetchall())==2
assert not db.execute(history_query,('2026-12-01','2026-12-31','','','','')).fetchall()
assert not db.execute(history_query,('2026-11-01','2026-11-30',"' OR 1=1 --","' OR 1=1 --",'','')).fetchall()
# Pre-range context must remain outside the selected P/L query and respect exact keys.
context_query=re.search(r'contextRows=db\.query\("([^"\n]+)"',source).group(1)
for day,stamp in [('2026-10-29','29/10/2026 16:00'),('2026-10-31','31/10/2026 16:00')]:
 db.execute(history_insert,('Saxo','A1',day,stamp,'AAOI','Long','1','10.00','USD 0.00','1'))
context=db.execute(context_query,('2026-11-30','A1','A1','Saxo','Saxo','2026-11-01','2026-11-01')).fetchall()
assert any(r[2]=='2026-10-31' for r in context)
assert not any(r[2]=='2026-10-29' for r in context)
assert len(db.execute(history_query,('2026-11-01','2026-11-30','A1','A1','Saxo','Saxo')).fetchall())==2
assert not db.execute(context_query,('2026-11-30','A1','A1','Missing','Missing','2026-11-01','2026-11-01')).fetchall()
print('Production monthly SQL and pre-range context tests passed (real SQLite).')

# Execute new production snapshot schema and queries against real SQLite; migration preserves old history.
open_source=(Path(__file__).parents[1]/'MCST.Watchdog/OpenPerformance.inl').read_text()
for schema in schemas: db.executescript(schema)
insert_sample=re.search(r'db\.insert\("(INSERT OR REPLACE INTO performance_samples[^"\n]+)"',open_source).group(1)
for stamp,amount in [('2026-12-01 09:00','10.00'),('2026-12-01 09:01','20.00'),('2026-12-19 14:32','4250.00')]:
 db.execute(insert_sample,('Saxo','A1','USD',stamp,amount,'2800.00','2400.00','source'))
db.execute(insert_sample,('Saxo','A1','USD','2026-12-19 14:32','4260.00','2800.00','2400.00','later'))
assert db.execute('SELECT COUNT(*) FROM performance_samples').fetchone()[0]==3
sample_query=re.search(r'inputs.samples=db\.query\("([^"\n]+)"',source).group(1)
closed_query=re.search(r'inputs.closed=db\.query\("([^"\n]+)"',source).group(1)
args=('Saxo','A1','USD','2026-12-01','2027-01-01')
selected=db.execute(sample_query,args).fetchall()
assert len(selected)==3 and selected[0][0]=='2026-12-01 09:00' and selected[-1][1]=='4260.00'
assert not db.execute(sample_query,('Saxo','OTHER','USD',*args[3:])).fetchall()
assert not db.execute(sample_query,('Saxo','A1','EUR',*args[3:])).fetchall()
# Both panels load all observations and closed events by exact account/profile and exclusive dates.
assert len(db.execute(closed_query,('Saxo','A1','2026-11-01','2026-12-01')).fetchall())==2
assert not db.execute(closed_query,('Saxo','OTHER','2026-11-01','2026-12-01')).fetchall()
assert not db.execute(closed_query,('Saxo','A1','2026-12-01','2027-01-01')).fetchall()
db.execute(insert_sample,('Other','A1','USD','2026-12-19 14:32','999.00','','','source'))
assert db.execute(sample_query,args).fetchall()==selected
# An end-boundary sample must not leak into the preceding month.
db.execute(insert_sample,('Saxo','A1','USD','2027-01-01 00:00','111.00','','','source'))
assert db.execute(sample_query,args).fetchall()==selected
assert db.execute('SELECT COUNT(*) FROM history').fetchone()[0]==4
db.commit()
backup=sqlite3.connect(':memory:');db.backup(backup)
assert backup.execute(sample_query,args).fetchall()==selected
print('Production open-performance migration, minute upsert, shared scoped input / exclusive month bounds and database reopen passed (real SQLite).')
