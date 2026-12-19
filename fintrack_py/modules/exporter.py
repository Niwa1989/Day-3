import csv
import json
from dataclasses import asdict
from models import Transaction

def export_to_csv(transactions: list[Transaction], filepath: str) -> None:
    with open(filepath, "w", encoding="utf-8", newline="") as stream:
        writer = csv.DictWriter(stream, fieldnames=["id", "title", "amount", "category", "tx_type"])
        writer.writeheader()
        writer.writerows(asdict(t) for t in transactions)

def export_to_json(transactions: list[Transaction], filepath: str) -> None:
    with open(filepath, "w", encoding="utf-8") as stream:
        json.dump([asdict(t) for t in transactions], stream, ensure_ascii=False, indent=2, allow_nan=False)
