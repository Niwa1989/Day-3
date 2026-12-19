from models import Transaction

class MemoryStorage:
    def __init__(self):
        self._items: list[Transaction] = []
        self._next_id = 1

    def add(self, title: str, amount: float, category: str, tx_type: str) -> Transaction:
        transaction = Transaction(self._next_id, title, amount, category, tx_type)
        self._items.append(transaction)
        self._next_id += 1
        return transaction

    def get_all(self) -> list[Transaction]:
        return list(self._items)
