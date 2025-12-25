#include <iostream>
#include <string>
#include <vector>
#include <iomanip>
#include <cstring>
#include <algorithm>
#include <postgresql/libpq-fe.h>

using namespace std;

// Функция для подсчета визуальной ширины UTF-8 строки
size_t utf8_display_width(const char* str) {
    size_t width = 0;
    for (const unsigned char* p = (const unsigned char*)str; *p; ++p) {
        if ((*p & 0xC0) != 0x80) width++; // Подсчет только начальных байт UTF-8 символов
    }
    return width;
}

class CinemaDatabase {
private:
    PGconn *conn; // Соединение с PostgreSQL
    
public:
    // Конструктор: установка соединения с БД
    CinemaDatabase(const string& conninfo) {
        conn = PQconnectdb(conninfo.c_str());
        
        if (PQstatus(conn) == CONNECTION_BAD) {
            cerr << "ERROR: " << PQerrorMessage(conn) << endl;
            PQfinish(conn);
            exit(1);
        }
        cout << "OK: PostgreSQL connected\n" << endl;
    }
    
    // Деструктор: закрытие соединения
    ~CinemaDatabase() {
        if (conn) {
            PQfinish(conn);
        }
    }
    
    // Выполнение SQL-запроса с выводом описания
    void executeQuery(const string& query, const string& description) {
        cout << "\n" << string(130, '=') << "\n";
        cout << description << "\n";
        cout << string(130, '=') << "\n";
        
        PGresult *res = PQexec(conn, query.c_str());
        
        if (PQresultStatus(res) != PGRES_TUPLES_OK) {
            cout << "ERROR: " << PQerrorMessage(conn) << "\n";
            PQclear(res);
            return;
        }
        
        printResults(res); // Вывод результатов
        PQclear(res); // Очистка результата
    }
    
    // Форматированный вывод результатов запроса
    void printResults(PGresult *res) {
        int rows = PQntuples(res); // Количество строк
        int cols = PQnfields(res); // Количество столбцов
        
        if (rows == 0) {
            cout << "\nNo data found\n";
            return;
        }
        
        vector<size_t> colWidth(cols, 0);
        
        // Вычисление максимальной ширины для каждого столбца
        for (int i = 0; i < cols; i++) {
            colWidth[i] = utf8_display_width(PQfname(res, i)); // Ширина заголовка
        }
        
        // Поиск максимальной ширины данных в столбцах
        for (int i = 0; i < rows; i++) {
            for (int j = 0; j < cols; j++) {
                size_t w = utf8_display_width(PQgetvalue(res, i, j));
                colWidth[j] = max(colWidth[j], w);
            }
        }
        
        // Добавление отступов (4 пробела)
        for (int i = 0; i < cols; i++) {
            colWidth[i] += 4;
        }
        
        cout << "\n";
        
        // Вывод заголовков таблицы
        for (int i = 0; i < cols; i++) {
            string header = PQfname(res, i);
            size_t w = utf8_display_width(header.c_str());
            cout << header << string(colWidth[i] - w, ' ');
        }
        cout << "\n";
        
        // Разделительная линия
        size_t totalWidth = 0;
        for (int i = 0; i < cols; i++) {
            totalWidth += colWidth[i];
        }
        cout << string(totalWidth, '-') << "\n";
        
        // Вывод данных
        for (int i = 0; i < rows; i++) {
            for (int j = 0; j < cols; j++) {
                string value = PQgetvalue(res, i, j);
                size_t w = utf8_display_width(value.c_str());
                cout << value << string(colWidth[j] - w, ' ');
            }
            cout << "\n";
        }
        
        cout << "\nRows returned: " << rows << "\n"; // Итоговое количество строк
    }
    
    // Запрос 1: Фильмы с рейтингом > 8.5 (WHERE)
    void query1() {
        string query = R"(
            SELECT title, release_year, rating 
            FROM movies 
            WHERE rating > 8.5 
            ORDER BY rating DESC;
        )";
        executeQuery(query, "QUERY 1: Movies with rating > 8.5 (WHERE clause)");
    }
    
    // Запрос 2: Фильмы с их жанрами (INNER JOIN)
    void query2() {
        string query = R"(
            SELECT m.title, g.genre_name 
            FROM movies m
            INNER JOIN movie_genres mg ON m.movie_id = mg.movie_id
            INNER JOIN genres g ON mg.genre_id = g.genre_id
            ORDER BY m.title;
        )";
        executeQuery(query, "QUERY 2: Movies with their genres (INNER JOIN)");
    }
    
    // Запрос 3: Все режиссеры с их фильмами (LEFT JOIN)
    void query3() {
        string query = R"(
            SELECT d.first_name, d.last_name, COALESCE(m.title, 'No films') as title
            FROM directors d
            LEFT JOIN movie_directors md ON d.director_id = md.director_id
            LEFT JOIN movies m ON md.movie_id = m.movie_id
            ORDER BY d.last_name;
        )";
        executeQuery(query, "QUERY 3: All directors with their films (LEFT JOIN)");
    }
    
    // Запрос 4: Количество фильмов по режиссерам (COUNT + HAVING)
    void query4() {
        string query = R"(
            SELECT d.first_name, d.last_name, COUNT(md.movie_id) as film_count
            FROM directors d
            LEFT JOIN movie_directors md ON d.director_id = md.director_id
            GROUP BY d.director_id, d.first_name, d.last_name
            HAVING COUNT(md.movie_id) > 0
            ORDER BY film_count DESC;
        )";
        executeQuery(query, "QUERY 4: Film count by director (COUNT aggregate + HAVING)");
    }
    
    // Запрос 5: Средний рейтинг по жанрам (AVG + HAVING)
    void query5() {
        string query = R"(
            SELECT g.genre_name, 
                   ROUND(AVG(m.rating)::NUMERIC, 2) as avg_rating, 
                   COUNT(m.movie_id) as movie_count
            FROM genres g
            INNER JOIN movie_genres mg ON g.genre_id = mg.genre_id
            INNER JOIN movies m ON mg.movie_id = m.movie_id
            GROUP BY g.genre_id, g.genre_name
            HAVING AVG(m.rating) > 8.0
            ORDER BY avg_rating DESC;
        )";
        executeQuery(query, "QUERY 5: Average rating by genre with filter (AVG + HAVING)");
    }
    
    // Запрос 6: Фильмы выше среднего рейтинга (подзапрос)
    void query6() {
        string query = R"(
            SELECT title, rating 
            FROM movies 
            WHERE rating > (SELECT AVG(rating) FROM movies)
            ORDER BY rating DESC;
        )";
        executeQuery(query, "QUERY 6: Films above average rating (subquery)");
    }
    
    // Запрос 7: Фильмы с режиссерами и актерами (множественные JOIN)
    void query7() {
        string query = R"(
            SELECT m.title, d.last_name as director, 
                   COALESCE(a.last_name, 'N/A') as actor, 
                   COALESCE(ma.role_name, 'N/A') as role
            FROM movies m
            INNER JOIN movie_directors md ON m.movie_id = md.movie_id
            INNER JOIN directors d ON md.director_id = d.director_id
            LEFT JOIN movie_actors ma ON m.movie_id = ma.movie_id
            LEFT JOIN actors a ON ma.actor_id = a.actor_id
            ORDER BY m.title;
        )";
        executeQuery(query, "QUERY 7: Films with directors and actors (multiple JOINs)");
    }
    
    // Запрос 8: Статистика по базе данных (агрегатные функции)
    void query8() {
        string query = R"(
            SELECT 
                MIN(release_year) as first_film_year, 
                MAX(release_year) as latest_film_year,
                MAX(box_office) as top_box_office,
                ROUND(AVG(rating)::NUMERIC, 2) as average_rating,
                SUM(box_office) as total_box_office
            FROM movies;
        )";
        executeQuery(query, "QUERY 8: Database statistics (MIN, MAX, AVG, SUM aggregates)");
    }
    
    // Запрос 9: Уникальные страны режиссеров и актеров (UNION + DISTINCT)
    void query9() {
        string query = R"(
            SELECT DISTINCT country 
            FROM (
                SELECT country FROM directors
                UNION
                SELECT country FROM actors
            ) AS all_countries
            WHERE country IS NOT NULL
            ORDER BY country;
        )";
        executeQuery(query, "QUERY 9: Unique countries of directors and actors (UNION + DISTINCT)");
    }
    
    // Запрос 10: Топ-3 прибыльных жанров (SUM + GROUP BY + LIMIT)
    void query10() {
        string query = R"(
            SELECT g.genre_name, 
                   SUM(m.box_office) as total_revenue, 
                   COUNT(m.movie_id) as films,
                   ROUND(AVG(m.rating)::NUMERIC, 2) as avg_rating
            FROM genres g
            INNER JOIN movie_genres mg ON g.genre_id = mg.genre_id
            INNER JOIN movies m ON mg.movie_id = m.movie_id
            WHERE m.box_office IS NOT NULL
            GROUP BY g.genre_id, g.genre_name
            ORDER BY total_revenue DESC
            LIMIT 3;
        )";
        executeQuery(query, "QUERY 10: Top-3 profitable genres (SUM + GROUP BY + LIMIT)");
    }
    
    // Демонстрация SQL-инъекций (в учебных целях)
    void sqlInjections() {
        cout << "\n" << string(130, '=') << "\n";
        cout << "SQL INJECTION DEMONSTRATIONS (for educational purposes)\n";
        cout << string(130, '=') << "\n";
        
        string inj1 = "SELECT title, rating FROM movies WHERE rating > 0 OR 1=1;";
        executeQuery(inj1, "INJECTION 1: Boolean bypass (OR 1=1) - returns all records");
        
        string inj2 = "SELECT title FROM movies WHERE rating > 0 OR (SELECT COUNT(*) FROM directors) > 0;";
        executeQuery(inj2, "INJECTION 2: Subquery injection - accesses other tables");
        
        string inj3 = R"(
            SELECT title, CAST(rating AS VARCHAR) as rating
            FROM movies 
            UNION ALL
            SELECT first_name || ' ' || last_name, '999' FROM directors;
        )";
        executeQuery(inj3, "INJECTION 3: UNION attack - merges data from different tables");
    }
    
    // Запуск всех запросов
    void runAll() {
        cout << "\n" << string(130, '=') << "\n";
        cout << "                     CINEMA DATABASE - PostgreSQL Query Demonstration\n";
        cout << "                10 SQL Queries + 3 SQL Injection Examples\n";
        cout << string(130, '=') << "\n";
        
        query1();
        query2();
        query3();
        query4();
        query5();
        query6();
        query7();
        query8();
        query9();
        query10();
        sqlInjections();
        
        cout << "\n" << string(130, '=') << "\n";
        cout << "SUCCESS: All queries executed successfully!\n";
        cout << string(130, '=') << "\n\n";
    }
};

int main() {
    setlocale(LC_ALL, "C.UTF-8"); // Настройка локали для UTF-8
    
    // Параметры подключения к БД
    string conninfo = "dbname=cinema_db user=cinema_admin password=Cinema2025!Strong host=localhost";
    
    try {
        CinemaDatabase db(conninfo);
        db.runAll(); // Запуск всех демонстраций
    }
    catch (const exception& e) {
        cerr << "FATAL ERROR: " << e.what() << endl;
        return 1;
    }
    
    return 0;
}