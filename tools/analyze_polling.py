#!/usr/bin/env python3
"""Summarize MouseTester captures without interpreting missing events as USB loss."""
import argparse
import csv
import json
import math
from pathlib import Path
from statistics import median, mean

def percentile(values, p):
    values = sorted(values)
    index = (len(values)-1)*p/100
    lower = math.floor(index)
    upper = math.ceil(index)
    return values[lower]+(values[upper]-values[lower])*(index-lower)

def summarize(path):
    with open(path, newline="", encoding="utf-8-sig") as file:
        if file.readline().strip() != "MouseTester":
            raise ValueError(f"{path}: not a MouseTester CSV")
        dpi = file.readline().strip()
        rows = list(csv.DictReader(file))
    times = [float(row["Time (ms)"]) for row in rows]
    if len(times)<4 or any(not math.isfinite(t) for t in times):
        raise ValueError(f"{path}: insufficient or invalid timestamps")
    intervals = [b-a for a,b in zip(times,times[1:])]
    if any(d<=0 for d in intervals):
        raise ValueError(f"{path}: timestamps not strictly increasing")
    # Match the Preview 7 analysis: discard first/last interval (button boundaries),
    # preserve all interior gaps including pauses.
    inner = intervals[1:-1]
    top = sorted(enumerate(inner,1), key=lambda x:x[1], reverse=True)[:5]
    return {
        "file": str(path), "dpi_metadata": dpi, "events": len(times),
        "interior_intervals": len(inner), "duration_s": round(sum(inner)/1000,4),
        "observed_event_rate_hz": round(1000/mean(inner),2),
        "median_ms": round(median(inner),4),
        "p95_ms": round(percentile(inner,95),4),
        "p99_ms": round(percentile(inner,99),4),
        "p999_ms": round(percentile(inner,99.9),4),
        "within_0_5_to_1_5_ms_pct": round(100*sum(.5<=v<=1.5 for v in inner)/len(inner),4),
        "gaps_over_2_ms": sum(v>2 for v in inner),
        "gaps_over_8_ms": sum(v>8 for v in inner),
        "largest_gaps": [{"start_ms":round(times[i],4),"interval_ms":round(v,4)} for i,v in top],
        "note": "Event intervals, not electrical USB polling or click latency. Interior gaps may be motion pauses; no outliers removed."
    }

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("csv", nargs="+", type=Path)
    args=parser.parse_args()
    for path in args.csv:
        try:
            print(json.dumps(summarize(path),ensure_ascii=False))
        except (OSError,ValueError,KeyError) as error:
            parser.exit(1,f"{error}\n")

if __name__=="__main__":
    main()
