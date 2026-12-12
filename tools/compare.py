#!/usr/bin/env python3
"""Summarize paired prototype and reference readings from a local CSV file."""
import argparse
import csv
import math
from pathlib import Path
from statistics import mean


def number(field):
    if not field or not field.strip():
        return None
    value = float(field)
    if not math.isfinite(value):
        raise ValueError("Sonsuz veya NaN değer kullanılamaz.")
    return value


def compare(path):
    fields = {"time_s", "prototype_bpm", "reference_bpm", "prototype_spo2", "reference_spo2"}
    with path.open(encoding="utf-8-sig", newline="") as stream:
        reader = csv.DictReader(stream)
        if not fields.issubset(reader.fieldnames or []):
            raise ValueError("CSV başlığı docs/test.md tablosuyla eşleşmeli.")
        rows = list(reader)
    if not rows:
        raise ValueError("CSV dosyasında ölçüm satırı yok.")
    report = {}
    for key in ("bpm", "spo2"):
        deltas = []
        for index, row in enumerate(rows, start=2):
            try:
                prototype = number(row[f"prototype_{key}"])
                reference = number(row[f"reference_{key}"])
            except ValueError as error:
                raise ValueError(f"Satır {index}, {key}: {error}") from error
            if prototype is not None and reference is not None:
                deltas.append(prototype - reference)
        report[key] = len(rows), deltas
    return report


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("csv", type=Path)
    args = parser.parse_args()
    try:
        report = compare(args.csv)
    except (OSError, ValueError) as error:
        parser.error(str(error))
    for key, (total, deltas) in report.items():
        unit = "BPM" if key == "bpm" else "yüzde puan"
        print(f"{key.upper()}  {len(deltas)}/{total} geçerli eşleşme ({len(deltas)/total:.1%})")
        if deltas:
            print(f"  Ortalama mutlak fark {mean(map(abs, deltas)):.2f} {unit}")
            print(f"  Prototip eksi referans {mean(deltas):+.2f} {unit}")


if __name__ == "__main__":
    main()
