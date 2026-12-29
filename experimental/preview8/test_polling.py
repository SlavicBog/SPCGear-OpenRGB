from pathlib import Path
from tempfile import TemporaryDirectory
from analyze_polling import summarize

with TemporaryDirectory() as tmp:
    path=Path(tmp)/"synthetic.csv"
    path.write_text("MouseTester\n400\nxCount,yCount,Time (ms),buttonflags\n"
                    "0,0,0,1\n1,0,20,0\n1,0,21,0\n1,0,22,0\n"
                    "1,0,32,0\n0,0,50,2\n")
    stats=summarize(path)
    assert stats["interior_intervals"]==3
    assert stats["median_ms"]==1 and stats["gaps_over_8_ms"]==1
    assert stats["largest_gaps"][0]=={"start_ms":22,"interval_ms":10}
print("Polling analyzer: endpoint exclusion and preserved interior gap passed")
