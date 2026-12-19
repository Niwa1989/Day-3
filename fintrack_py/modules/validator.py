from math import isfinite

ALLOWED_TYPES = {"income", "expense"}

def validate_transaction(title: str, amount: float, category: str, tx_type: str) -> tuple[bool, str]:
    if not title.strip():
        return False, "Название не может быть пустым."
    if not isfinite(amount) or amount <= 0:
        return False, "Сумма должна быть конечным числом больше нуля."
    if not category.strip():
        return False, "Категория не может быть пустой."
    if tx_type not in ALLOWED_TYPES:
        return False, "Тип операции: income или expense."
    return True, "OK"
