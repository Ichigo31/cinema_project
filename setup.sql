CREATE TABLE movies (
    movie_id SERIAL PRIMARY KEY,
    title VARCHAR(255) NOT NULL,
    release_year INTEGER CHECK (release_year >= 1888 AND release_year <= 2100),
    duration INTEGER CHECK (duration > 0),
    rating DECIMAL(3,1) CHECK (rating >= 0 AND rating <= 10),
    box_office BIGINT,
    description TEXT,
    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP
);

CREATE TABLE genres (
    genre_id SERIAL PRIMARY KEY,
    genre_name VARCHAR(100) NOT NULL UNIQUE,
    description TEXT
);

CREATE TABLE movie_genres (
    movie_id INTEGER REFERENCES movies(movie_id) ON DELETE CASCADE,
    genre_id INTEGER REFERENCES genres(genre_id) ON DELETE CASCADE,
    PRIMARY KEY (movie_id, genre_id)
);

CREATE TABLE directors (
    director_id SERIAL PRIMARY KEY,
    first_name VARCHAR(100) NOT NULL,
    last_name VARCHAR(100) NOT NULL,
    birth_year INTEGER,
    country VARCHAR(100),
    biography TEXT
);

CREATE TABLE movie_directors (
    movie_id INTEGER REFERENCES movies(movie_id) ON DELETE CASCADE,
    director_id INTEGER REFERENCES directors(director_id) ON DELETE CASCADE,
    PRIMARY KEY (movie_id, director_id)
);

CREATE TABLE actors (
    actor_id SERIAL PRIMARY KEY,
    first_name VARCHAR(100) NOT NULL,
    last_name VARCHAR(100) NOT NULL,
    birth_year INTEGER,
    country VARCHAR(100)
);

CREATE TABLE movie_actors (
    movie_id INTEGER REFERENCES movies(movie_id) ON DELETE CASCADE,
    actor_id INTEGER REFERENCES actors(actor_id) ON DELETE CASCADE,
    role_name VARCHAR(200),
    PRIMARY KEY (movie_id, actor_id)
);

-- ЗАПОЛНЕНИЕ ДАННЫМИ
INSERT INTO genres (genre_name, description) VALUES
('Драма', 'Серьезные истории о жизни'),
('Комедия', 'Юмористические фильмы'),
('Боевик', 'Экшн и приключения'),
('Научная фантастика', 'Фантастика и технологии'),
('Триллер', 'Напряженные истории'),
('Ужасы', 'Фильмы ужасов'),
('Романтика', 'Романтические истории');

INSERT INTO directors (first_name, last_name, birth_year, country) VALUES
('Кристофер', 'Нолан', 1970, 'Великобритания'),
('Квентин', 'Тарантино', 1963, 'США'),
('Стивен', 'Спилберг', 1946, 'США'),
('Дени', 'Вильнёв', 1967, 'Канада'),
('Мартин', 'Скорсезе', 1942, 'США');

INSERT INTO actors (first_name, last_name, birth_year, country) VALUES
('Леонардо', 'ДиКаприо', 1974, 'США'),
('Марго', 'Робби', 1990, 'Австралия'),
('Мэттью', 'МакКонахи', 1969, 'США'),
('Райан', 'Гослинг', 1980, 'Канада'),
('Анна', 'де Армас', 1988, 'Куба'),
('Христиан', 'Бэйл', 1974, 'Великобритания');

INSERT INTO movies (title, release_year, duration, rating, box_office, description) VALUES
('Начало', 2010, 148, 8.8, 829895144, 'Фильм о проникновении в сны'),
('Интерстеллар', 2014, 169, 8.6, 677471339, 'Космическая одиссея'),
('Тёмный рыцарь', 2008, 152, 9.0, 1004558444, 'История о Бэтмене'),
('Бегущий по лезвию 2049', 2017, 164, 8.0, 259239658, 'Научно-фантастический нуар'),
('Криминальное чтиво', 1994, 154, 8.9, 213928762, 'Культовая криминальная драма'),
('Список Шиндлера', 1993, 195, 8.9, 322161245, 'Военная драма о холокосте'),
('Волк с Уолл-стрит', 2013, 180, 8.2, 392000694, 'История о биржевом мошеннике');

INSERT INTO movie_genres (movie_id, genre_id) VALUES
(1, 1), (1, 4), (1, 5), (2, 1), (2, 4), (3, 3), (3, 5), 
(4, 1), (4, 4), (5, 1), (5, 5), (6, 1), (7, 1), (7, 2);

INSERT INTO movie_directors (movie_id, director_id) VALUES
(1, 1), (2, 1), (3, 1), (4, 4), (5, 2), (6, 3), (7, 5);

INSERT INTO movie_actors (movie_id, actor_id, role_name) VALUES
(1, 1, 'Дом Кобб'), (2, 3, 'Купер'), (3, 6, 'Брюс Уэйн'), 
(4, 4, 'Офицер К'), (4, 5, 'Джой'), (7, 1, 'Джордан Белфорт'), 
(7, 2, 'Наоми Лапалья');

-- ГОТОВО!
SELECT 'Cinema database setup complete!' as status;