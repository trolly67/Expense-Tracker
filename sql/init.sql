-- Схема для пустой базы expense_tracker.
-- Повторный запуск упадёт, если таблицы уже существуют.

CREATE TABLE categories (
    id SERIAL PRIMARY KEY,
    name VARCHAR(100) NOT NULL,
    type VARCHAR(10) NOT NULL,
    CONSTRAINT categories_name_not_empty CHECK (btrim(name) <> ''),
    CONSTRAINT categories_type_check CHECK (type IN ('income', 'expense')),
    CONSTRAINT categories_name_type_unique UNIQUE (name, type)
);

CREATE TABLE transactions (
    id SERIAL PRIMARY KEY,
    amount NUMERIC(12,2) NOT NULL,
    type VARCHAR(10) NOT NULL,
    description TEXT,
    date DATE NOT NULL,
    category_id INTEGER NOT NULL REFERENCES categories (id) ON DELETE RESTRICT,
    CONSTRAINT transactions_amount_positive CHECK (amount > 0),
    CONSTRAINT transactions_type_check CHECK (type IN ('income', 'expense'))
);

CREATE INDEX transactions_date_idx ON transactions (date);

CREATE INDEX transactions_category_id_idx ON transactions (category_id);

INSERT INTO categories (name, type) VALUES
    ('Salary', 'income'),
    ('Other income', 'income'),
    ('Scholarship', 'income'),
    ('Food', 'expense'),
    ('Transport', 'expense'),
    ('Entertainment', 'expense'),
    ('Shopping', 'expense'),
    ('Utilities', 'expense'),
    ('Health', 'expense'),
    ('Other', 'expense');
