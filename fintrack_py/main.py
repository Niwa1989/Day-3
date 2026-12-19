from storage import MemoryStorage
from modules.validator import validate_transaction
from modules.analytics import calculate_totals, expenses_by_category
from modules.exporter import export_to_csv, export_to_json


def run():
    db = MemoryStorage()
    while True:
        print("\n=== FinTrack ===")
        print("1. Добавить операцию | 2. Список | 3. Аналитика | 4. Экспорт | 0. Выход")
        command = input("Выбор: ").strip()
        if command == "0":
            return
        if command == "1":
            title = input("Название: ").strip()
            try:
                amount = float(input("Сумма: "))
            except ValueError:
                print("Ошибка: введите число.")
                continue
            category = input("Категория: ").strip()
            tx_type = input("Тип (income/expense): ").strip()
            valid, message = validate_transaction(title, amount, category, tx_type)
            if valid:
                db.add(title, amount, category, tx_type)
                print("Операция сохранена.")
            else:
                print("Ошибка:", message)
        elif command == "2":
            items = db.get_all()
            if not items:
                print("Операций пока нет.")
            for t in items:
                print(f"[{t.id}] {t.title}: {t.amount:.2f} | {t.category} | {t.tx_type}")
        elif command == "3":
            totals = calculate_totals(db.get_all())
            print(f"Доход: {totals['income']:.2f}; расход: {totals['expense']:.2f}; баланс: {totals['balance']:.2f}")
            for category, amount in expenses_by_category(db.get_all()).items():
                print(f"  {category}: {amount:.2f}")
        elif command == "4":
            fmt = input("Формат (csv/json): ").strip().lower()
            exporters = {"csv": export_to_csv, "json": export_to_json}
            if fmt not in exporters:
                print("Неизвестный формат.")
                continue
            path = input("Путь к файлу (существующий файл будет перезаписан): ").strip()
            if not path:
                print("Путь не должен быть пустым.")
                continue
            try:
                exporters[fmt](db.get_all(), path)
                print("Экспорт выполнен.")
            except (OSError, ValueError) as error:
                print("Не удалось сохранить файл:", error)
        else:
            print("Неизвестный пункт меню.")


if __name__ == "__main__":
    try:
        run()
    except (EOFError, KeyboardInterrupt):
        print("\nРабота завершена.")
