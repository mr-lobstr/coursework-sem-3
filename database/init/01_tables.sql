CREATE TABLE roles (
    id SERIAL PRIMARY KEY,
    name VARCHAR(50) NOT NULL UNIQUE
);


CREATE TABLE users (
    id SERIAL PRIMARY KEY,
    role_id INTEGER NOT NULL REFERENCES roles(id),
    surname VARCHAR(50) NOT NULL,
    name VARCHAR(50) NOT NULL,
    middle_name VARCHAR(50),
    login VARCHAR(50) NOT NULL UNIQUE,
    password_hash VARCHAR(32) NOT NULL,
    salt VARCHAR(32) NOT NULL,
    password_status VARCHAR(20) NOT NULL CHECK (
        password_status IN (
            'set_admin',
            'set_user',
            'reset'
        )
    )
);


CREATE TABLE groups (
    id SERIAL PRIMARY KEY,
    name VARCHAR(20) NOT NULL UNIQUE,
    start_year INTEGER CHECK (start_year >= 2000)
);


CREATE TABLE subjects (
    id SERIAL PRIMARY KEY,
    name VARCHAR(200) UNIQUE NOT NULL,
    description TEXT
);


CREATE TABLE students_data (
    id SERIAL PRIMARY KEY,
    user_id INTEGER UNIQUE NOT NULL REFERENCES users(id),
    group_id INTEGER NOT NULL REFERENCES groups(id),
    enrollment_date DATE NOT NULL
);


CREATE TABLE admins_data (
    id SERIAL PRIMARY KEY,
    user_id INTEGER UNIQUE NOT NULL REFERENCES users(id),
    position VARCHAR(100) NOT NULL
);


CREATE TABLE teachers_data (
    id SERIAL PRIMARY KEY,
    user_id INTEGER UNIQUE NOT NULL REFERENCES users(id),
    position VARCHAR(200) NOT NULL,
    academic_degree VARCHAR(20) CHECK (
        academic_degree IN (
            'кандидат наук',
            'доктор наук',
            NULL
        )
    ),
    academic_rank VARCHAR(20) CHECK (
        academic_rank IN (
            'доцент',
            'профессор',
            NULL
        )
    )
);


CREATE TABLE courses (
    id SERIAL PRIMARY KEY,
    name VARCHAR(200) NOT NULL UNIQUE,
    subject_id INTEGER NOT NULL REFERENCES subjects(id),
    author_id INTEGER NOT NULL REFERENCES users(id),
    semester_number INTEGER NOT NULL CHECK (
        semester_number BETWEEN 1 AND 12
    ),
    description TEXT
);


CREATE TABLE courses_teachers (
    course_id INTEGER NOT NULL REFERENCES courses(id),
    teacher_id INTEGER NOT NULL REFERENCES users(id)
);


CREATE TABLE courses_groups (
    course_id INTEGER NOT NULL REFERENCES courses(id),
    group_id INTEGER NOT NULL REFERENCES groups(id)
);


CREATE TABLE tests (
    id SERIAL PRIMARY KEY,
    course_id INTEGER NOT NULL REFERENCES courses(id),
    author_id INTEGER NOT NULL REFERENCES users(id),
    name VARCHAR(200) NOT NULL UNIQUE,
    max_points INTEGER NOT NULL DEFAULT 0,
    attempts_limit INTEGER NOT NULL,
    resulting_attempt VARCHAR(4) NOT NULL CHECK (
        resulting_attempt IN (
            'last',
            'best'
        )
    ),
    result_view_mode VARCHAR(20) NOT NULL CHECK (
        result_view_mode IN (
            'only_points',
            'incorrect_answers',
            'with_details'
        )
    ),
    duration_limit INTEGER NOT NULL,
    available_from TIMESTAMP NOT NULL,
    available_until TIMESTAMP NOT NULL,
    description TEXT
);


CREATE TABLE questions_types (
    id SERIAL PRIMARY KEY,
    name VARCHAR(100) NOT NULL
);


CREATE TABLE questions (
    id SERIAL PRIMARY KEY,
    type_id INTEGER NOT NULL REFERENCES questions_types(id),
    test_id INTEGER NOT NULL REFERENCES tests(id),
    number INTEGER,
    text TEXT NOT NULL,
    max_points INTEGER NOT NULL,
    specification JSON NOT NULL,
    right_answer JSON
);


CREATE TABLE attempts (
    id SERIAL PRIMARY KEY,
    test_id INTEGER NOT NULL REFERENCES tests(id),
    student_id INTEGER NOT NULL REFERENCES users(id),
    percentage_result REAL,
    start TIMESTAMP NOT NULL,
    finish TIMESTAMP
);


CREATE TABLE answers (
    id SERIAL PRIMARY KEY,
    question_id INTEGER NOT NULL REFERENCES questions(id),
    attempt_id INTEGER NOT NULL REFERENCES attempts(id),
    answer JSON NOT NULL
);


CREATE TABLE answers_results (
    id SERIAL PRIMARY KEY,
    answer_id INTEGER NOT NULL REFERENCES answers(id),
    points INTEGER NOT NULL,
    percentage REAL NOT NULL,
    details JSON NOT NULL
);