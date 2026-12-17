-- Схема PostgreSQL. Приложение создаёт её само при первом подключении.
CREATE TABLE IF NOT EXISTS contacts (
    id         INTEGER PRIMARY KEY,
    last_name  TEXT NOT NULL,
    first_name TEXT NOT NULL,
    patronymic TEXT NOT NULL DEFAULT '',
    address    TEXT NOT NULL DEFAULT '',
    birth_date DATE,
    email      TEXT NOT NULL
);

CREATE TABLE IF NOT EXISTS phones (
    id         SERIAL PRIMARY KEY,
    contact_id INTEGER NOT NULL REFERENCES contacts(id) ON DELETE CASCADE,
    phone_type TEXT NOT NULL CHECK (phone_type IN ('work','home','service')),
    number     TEXT NOT NULL
);

CREATE INDEX IF NOT EXISTS phones_contact_idx ON phones(contact_id);
