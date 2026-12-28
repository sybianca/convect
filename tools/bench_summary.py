# SPDX-License-Identifier: AGPL-3.0-only
"""Agrège les passages de convect-bench sans confondre temps CPU et temps écoulé."""
import csv
import sys
from collections import defaultdict
from statistics import median


def summarize(paths):
    groups = defaultdict(list)
    for path in paths:
        with open(path) as stream:
            for row in csv.DictReader(stream):
                key = tuple(int(row[k]) for k in ('sample_rate', 'block_size', 'factor'))
                groups[key + (row['scenario'],)].append(row)
    writer = csv.writer(sys.stdout, lineterminator='\n')
    writer.writerow(['hz','block','factor','scenario','latency_samples','latency_ms',
                     'median_cpu_pct','max_cpu_pct','max_p99_us','max_wall_us',
                     'max_deadline_pct','blocks','misses'])
    if len(groups) != 90:
        raise ValueError('Matrice de mesures incomplète')
    for (hz,block,factor,scenario), rows in sorted(groups.items()):
        latency = {int(r['latency_samples']) for r in rows}
        if len(latency)!=1 or len(rows)!=len(paths)*(3 if scenario=='preset' else 1):
            raise ValueError('Série incohérente')
        samples = latency.pop()
        def values(name):
            return [float(r[name]) for r in rows]
        writer.writerow([hz,block,factor,scenario,samples,round(samples*1000/hz,4),
                         median(values('mean_cpu_pct')),max(values('mean_cpu_pct')),
                         max(values('p99_wall_us')),max(values('max_wall_us')),
                         max(values('max_deadline_pct')),int(sum(values('blocks'))),
                         int(sum(values('deadline_misses')))])


if __name__ == '__main__':
    summarize(sys.argv[1:])
