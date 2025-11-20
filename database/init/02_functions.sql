CREATE OR REPLACE FUNCTION get_students_by_group(group_id INTEGER)
RETURNS SETOF users AS $$
BEGIN
    RETURN QUERY
    SELECT u.*
    FROM users u
    JOIN students_data s ON s.user_id = u.id
    WHERE s.group_id = group_id
	ORDER BY
        u.surname ASC,
        u.name ASC,
        u.middle_name ASC;
END;
$$ LANGUAGE plpgsql;


CREATE OR REPLACE FUNCTION get_groups_by_course(course_id INTEGER)
RETURNS SETOF groups AS $$
BEGIN
    RETURN QUERY
    SELECT g.*
    FROM groups g
    JOIN courses_groups cg ON cg.group_id = g.id
    WHERE cg.course_id = course_id;
END;
$$ LANGUAGE plpgsql;


CREATE OR REPLACE FUNCTION get_teachers_by_course(course_id INTEGER)
RETURNS SETOF users AS $$
BEGIN
    RETURN QUERY
    SELECT u.*
    FROM users u
    JOIN courses_teachers ct ON ct.teacher_id = u.id
    WHERE ct.course_id = course_id;
END;
$$ LANGUAGE plpgsql;


CREATE OR REPLACE FUNCTION get_courses_by_teacher(teacher_id INTEGER)
RETURNS SETOF courses AS $$
BEGIN
    RETURN QUERY
    SELECT c.*
    FROM courses c
    JOIN courses_teachers ct ON ct.course_id = c.id
    WHERE ct.teacher_id = teacher_id;
END;
$$ LANGUAGE plpgsql;


CREATE OR REPLACE FUNCTION get_subjects_by_teacher(teacher_id INTEGER)
RETURNS SETOF subjects AS $$
BEGIN
    RETURN QUERY
    SELECT DISTINCT s.*
    FROM subjects s
    JOIN courses c ON c.subject_id = s.id
    JOIN courses_teachers ct ON ct.course_id = c.id
    WHERE ct.teacher_id = teacher_id;
END;
$$ LANGUAGE plpgsql;


CREATE OR REPLACE FUNCTION get_answers_results_by_attempt(attempt_id INTEGER)
RETURNS SETOF answers_results AS $$
BEGIN
    RETURN QUERY
    SELECT ar.*
    FROM answers_results ar
    JOIN answers a ON a.id = ar.answer_id
    WHERE a.attempt_id = attempt_id
    ORDER BY ar.id;
END;
$$ LANGUAGE plpgsql;


CREATE OR REPLACE FUNCTION get_result_by_student(
    test_id INTEGER,
    user_id INTEGER
)
RETURNS TABLE (
    attempt_id INTEGER,
    points INTEGER,
    percentage REAL,
    max_points INTEGER
)
AS $$
    DECLARE res_method TEXT;
BEGIN
    SELECT resulting_attempt INTO res_method
    FROM tests
    WHERE id = test_id;

    RETURN QUERY
    WITH selected_attempt AS (
        SELECT a.id AS attempt_id, a.percentage_result
        FROM attempts a
        WHERE a.test_id = test_id
          AND a.student_id = user_id
        ORDER BY
            CASE WHEN res_method = 'best' THEN a.percentage_result END DESC,
            CASE WHEN res_method = 'last' THEN a.id END DESC
        LIMIT 1
    )
    SELECT
        sa.attempt_id,
        ROUND(
            (t.max_points::numeric * sa.percentage_result::numeric) / 100, 0 
        )::integer AS points,
        sa.percentage_result AS percentage,
        t.max_points
    FROM selected_attempt sa
    JOIN tests t ON t.id = test_id;
END;
$$ LANGUAGE plpgsql;


CREATE OR REPLACE FUNCTION get_results_by_group(
    test_id INTEGER,
    group_id INTEGER
)
RETURNS TABLE (
    user_id INTEGER,
    attempt_id INTEGER,
    points INTEGER,
    percentage REAL,
    max_points INTEGER
)
AS $$
DECLARE
    student RECORD;
    result RECORD;
BEGIN
    FOR student IN
        SELECT id AS user_id FROM get_students_by_group(group_id)
    LOOP
        FOR result IN
            SELECT * FROM get_result_by_student(test_id, student.user_id)
        LOOP
            user_id := student.user_id;
            attempt_id := result.attempt_id;
            points := result.points;
            percentage := result.percentage;
            max_points := result.max_points;
            RETURN NEXT;
        END LOOP;
    END LOOP;
END;
$$ LANGUAGE plpgsql;



CREATE OR REPLACE FUNCTION get_test_average(test_id INTEGER)
RETURNS TABLE (
    avg_points INTEGER,
    avg_percentage REAL,
    students_count INTEGER
)
AS $$
BEGIN
    RETURN QUERY
    SELECT 
        ROUND(AVG(r.points)::numeric, 0)::integer      AS avg_points,
        ROUND(AVG(r.percentage)::numeric, 1)::real     AS avg_percentage,
        COUNT(*)::integer                              AS students_count
    FROM (
        SELECT DISTINCT a.student_id
        FROM attempts a
        WHERE a.test_id = test_id
          AND a.percentage_result IS NOT NULL
    ) att
    JOIN LATERAL get_result_by_student(test_id, att.student_id) r ON TRUE;
END;
$$ LANGUAGE plpgsql;


CREATE OR REPLACE FUNCTION get_test_average_by_group(
    test_id INTEGER,
    group_id INTEGER
)
RETURNS TABLE (
    avg_points INTEGER,
    avg_percentage REAL,
    students_count INTEGER
)
AS $$
BEGIN
    RETURN QUERY
    SELECT 
        ROUND(AVG(r.points)::numeric, 0)::integer      AS avg_points,
        ROUND(AVG(r.percentage)::numeric, 1)::real     AS avg_percentage,
        COUNT(*)::integer                              AS students_count
    FROM get_results_by_group(test_id, group_id) r;
END;
$$ LANGUAGE plpgsql;


CREATE OR REPLACE FUNCTION get_test_average_time(
    test_id_input INTEGER
)
RETURNS TABLE (
    avg_minutes INTEGER,
    avg_seconds INTEGER
)
AS $$
BEGIN
    RETURN QUERY
    WITH finished_attempts AS (
        SELECT (a.finish - a.start) AS duration
        FROM attempts a
        WHERE a.test_id = test_id_input
          AND a.finish IS NOT NULL
          AND a.percentage_result IS NOT NULL
    ),
    agg AS (
        SELECT EXTRACT(EPOCH FROM AVG(duration))::numeric AS total_seconds
        FROM finished_attempts
    )
    SELECT
        FLOOR(total_seconds / 60)::integer AS avg_minutes,
        ROUND(total_seconds - FLOOR(total_seconds / 60) * 60)::integer AS avg_seconds
    FROM agg
    WHERE total_seconds IS NOT NULL;
END;
$$ LANGUAGE plpgsql;


CREATE OR REPLACE FUNCTION get_test_average_time_by_group(
    test_id_input INTEGER,
    group_id_input INTEGER
)
RETURNS TABLE (
    avg_minutes INTEGER,
    avg_seconds INTEGER
)
AS $$
BEGIN
    RETURN QUERY
    WITH finished_attempts AS (
        SELECT (a.finish - a.start) AS duration
        FROM attempts a
        JOIN students_data sd ON sd.user_id = a.student_id
        WHERE a.test_id = test_id_input
          AND sd.group_id = group_id_input
          AND a.finish IS NOT NULL
          AND a.percentage_result IS NOT NULL
    ),
    agg AS (
        SELECT EXTRACT(EPOCH FROM AVG(duration))::numeric AS total_seconds
        FROM finished_attempts
    )
    SELECT
        FLOOR(total_seconds / 60)::integer AS avg_minutes,
        ROUND(total_seconds - FLOOR(total_seconds / 60) * 60)::integer AS avg_seconds
    FROM agg
    WHERE total_seconds IS NOT NULL;
END;
$$ LANGUAGE plpgsql;


-- //////////////////////////////////////////////////
-- //////////////////////////////////////////////////
-- //////////////////////////////////////////////////
-- //////////////////////////////////////////////////

CREATE OR REPLACE FUNCTION get_question_points_distribution(
    question_id_input INTEGER
)
RETURNS TABLE (
    points INTEGER,
    students_count INTEGER
)
AS $$
BEGIN
    RETURN QUERY
    SELECT
        ar.points,
        COUNT(DISTINCT at.student_id)::integer AS students_count
    FROM answers_results ar
    JOIN answers a ON a.id = ar.answer_id
    JOIN attempts at ON at.id = a.attempt_id
    WHERE a.question_id = question_id_input
      AND at.percentage_result IS NOT NULL
      AND at.finish IS NOT NULL
    GROUP BY ar.points
    ORDER BY ar.points;
END;
$$ LANGUAGE plpgsql;


CREATE OR REPLACE FUNCTION get_question_points_distribution_by_group(
    question_id_input INTEGER,
    group_id_input INTEGER
)
RETURNS TABLE (
    points INTEGER,
    students_count INTEGER
)
AS $$
BEGIN
    RETURN QUERY
    SELECT
        ar.points,
        COUNT(DISTINCT at.student_id)::integer AS students_count
    FROM answers_results ar
    JOIN answers a       ON a.id = ar.answer_id
    JOIN attempts at     ON at.id = a.attempt_id
    JOIN students_data sd ON sd.user_id = at.student_id
    WHERE a.question_id = question_id_input
      AND sd.group_id = group_id_input
      AND at.percentage_result IS NOT NULL
      AND at.finish IS NOT NULL
    GROUP BY ar.points
    ORDER BY ar.points;
END;
$$ LANGUAGE plpgsql;


CREATE OR REPLACE FUNCTION get_choice_answers_distribution(
    question_id_input INTEGER
)
RETURNS TABLE (
    answer_index INTEGER,
    students_count INTEGER
)
AS $$
DECLARE
    variants JSONB;
    max_index INTEGER;
BEGIN
    SELECT specification->'choice_answers'
    INTO variants
    FROM questions
    WHERE id = question_id_input;

    max_index := jsonb_array_length(variants) - 1;

    RETURN QUERY
    SELECT
        idx AS answer_index,
        (
            SELECT COUNT(DISTINCT at.student_id)
            FROM answers a
            JOIN attempts at ON at.id = a.attempt_id
            WHERE a.question_id = question_id_input
              AND at.finish IS NOT NULL
              AND at.percentage_result IS NOT NULL
              AND a.answer @> to_jsonb(idx)::jsonb
        )::integer AS students_count
    FROM generate_series(0, max_index) AS gs(idx);
END;
$$ LANGUAGE plpgsql;


CREATE OR REPLACE FUNCTION get_choice_answers_distribution_by_group(
    question_id_input INTEGER,
    group_id_input INTEGER
)
RETURNS TABLE (
    answer_index INTEGER,
    students_count INTEGER
)
AS $$
DECLARE
    variants JSONB;
    max_index INTEGER;
BEGIN
    SELECT specification->'choice_answers'
    INTO variants
    FROM questions
    WHERE id = question_id_input;

    max_index := jsonb_array_length(variants) - 1;

    RETURN QUERY
    SELECT
        idx AS answer_index,
        (
            SELECT COUNT(DISTINCT at.student_id)
            FROM answers a
            JOIN attempts at ON at.id = a.attempt_id
            JOIN students_data sd ON sd.user_id = at.student_id
            WHERE a.question_id = question_id_input
              AND sd.group_id = group_id_input
              AND at.finish IS NOT NULL
              AND at.percentage_result IS NOT NULL
              AND a.answer @> to_jsonb(idx)::jsonb
        )::integer AS students_count
    FROM generate_series(0, max_index) AS gs(idx);
END;
$$ LANGUAGE plpgsql;
