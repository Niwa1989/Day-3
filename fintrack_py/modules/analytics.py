from models import Transaction

def calculate_totals(transactions: list[Transaction]) -> dict[str, float]:
    income = sum((t.amount for t in transactions if t.tx_type == "income"), 0.0)
    expense = sum((t.amount for t in transactions if t.tx_type == "expense"), 0.0)
    return {"income": income, "expense": expense, "balance": income - expense}

def expenses_by_category(transactions: list[Transaction]) -> dict[str, float]:
    result: dict[str, float] = {}
    for transaction in transactions:
        if transaction.tx_type == "expense":
            result[transaction.category] = result.get(transaction.category, 0.0) + transaction.amount
    return result
