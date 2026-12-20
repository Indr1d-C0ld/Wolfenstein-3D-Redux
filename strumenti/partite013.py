"""Replay the same map with both render banks and compare complete combat traces."""
import concurrent.futures
import confronta012 as qa
qa.work=qa.root/'.re/013'
qa.work.mkdir(exist_ok=True)
if not (qa.build/'pilota012').is_file():qa.compile_test()
qa.route('diretta')
qa.route('premio')
cases=[(43,'avanzata','diretta'),(73,'avanzata','diretta'),(43,'classica','diretta'),(43,'avanzata','premio')]
with concurrent.futures.ThreadPoolExecutor(4) as pool:
    results=list(pool.map(qa.play,[(v,*case) for case in cases for v in (('013',) if '--reuse-010' in qa.sys.argv else ('010','013'))]))
assert all(results)
for path in sorted(qa.work.glob('013-*.log')):
    def trace(file):
        return [s for s in file.read_text().splitlines() if s.startswith(('T010 ','USE ','STAT ','EXIT_OK'))]
    a=trace(path)
    b=trace(path.with_name(path.name.replace('013-','010-')))
    assert a and a==b,(path,len(a),len(b))
    print(path.name,len(a),'eventi identici')
