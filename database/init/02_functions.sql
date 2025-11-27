CREATE OR REPLACE FUNCTION get_students_by_group(in_group_id INTEGER)
RETURNS SETOF users AS $$
BEGIN
    RETURN QUERY
    SELECT u.*
    FROM users u
    JOIN students_data s ON s.user_id = u.id
    WHERE s.group_id = in_group_id
	ORDER BY
        u.surname ASC,
        u.name ASC,
        u.middle_name ASC;
END;
$$ LANGUAGE plpgsql;


CREATE OR REPLACE FUNCTION get_groups_by_course(in_course_id INTEGER)
RETURNS SETOF groups AS $$
BEGIN
    RETURN QUERY
    SELECT g.*
    FROM groups g
    JOIN courses_groups cg ON cg.group_id = g.id
    WHERE cg.course_id = in_course_id;
END;
$$ LANGUAGE plpgsql;


CREATE OR REPLACE FUNCTION get_teachers_by_course(in_course_id INTEGER)
RETURNS SETOF users AS $$
BEGIN
    RETURN QUERY
    SELECT u.*
    FROM users u
    JOIN courses_teachers ct ON ct.teacher_id = u.id
    WHERE ct.course_id = in_course_id;
END;
$$ LANGUAGE plpgsql;


CREATE OR REPLACE FUNCTION get_courses_by_teacher(in_teacher_id INTEGER)
RETURNS SETOF courses AS $$
BEGIN
    RETURN QUERY
    SELECT c.*
    FROM courses c
    JOIN courses_teachers ct ON ct.course_id = c.id
    WHERE ct.teacher_id = in_teacher_id;
END;
$$ LANGUAGE plpgsql;


CREATE OR REPLACE FUNCTION get_subjects_by_teacher(in_teacher_id INTEGER)
RETURNS SETOF subjects AS $$
BEGIN
    RETURN QUERY
    SELECT DISTINCT s.*
    FROM subjects s
    JOIN courses c ON c.subject_id = s.id
    JOIN courses_teachers ct ON ct.course_id = c.id
    WHERE ct.teacher_id = in_teacher_id;
END;
$$ LANGUAGE plpgsql;


CREATE OR REPLACE FUNCTION get_answers_results_by_attempt(in_attempt_id INTEGER)
RETURNS SETOF answers_results AS $$
BEGIN
    RETURN QUERY
    SELECT ar.*
    FROM answers_results ar
    JOIN answers a ON a.id = ar.answer_id
    WHERE a.attempt_id = in_attempt_id
    ORDER BY ar.id;
END;
$$ LANGUAGE plpgsql;


CREATE OR REPLACE FUNCTION get_student_attempt_stats(
    p_test_id INTEGER,
    p_student_id INTEGER
)
RETURNS TABLE (
    unfinished_cnt INTEGER,
    attempts_cnt INTEGER
) AS $$
BEGIN
    RETURN QUERY
    SELECT
        COUNT(*) FILTER (WHERE finish IS NULL)::INTEGER AS unfinished_cnt,
        COUNT(*)::INTEGER AS attempts_cnt
    FROM attempts
    WHERE test_id = p_test_id
      AND student_id = p_student_id;
END;
$$ LANGUAGE plpgsql STABLE;




CREATE OR REPLACE FUNCTION get_result_by_student(
    in_test_id INTEGER,
    in_user_id INTEGER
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
    WHERE id = in_test_id;

    RETURN QUERY
    WITH selected_attempt AS (
        SELECT a.id AS attempt_id, a.percentage_result
        FROM attempts a
        WHERE a.test_id = in_test_id
          AND a.student_id = in_user_id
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
    JOIN tests t ON t.id = in_test_id;
END;
$$ LANGUAGE plpgsql;


CREATE OR REPLACE FUNCTION get_results_by_group(
    in_test_id INTEGER,
    in_group_id INTEGER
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
        SELECT id AS user_id FROM get_students_by_group(in_group_id)
    LOOP
        FOR result IN
            SELECT * FROM get_result_by_student(in_test_id, student.user_id)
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



CREATE OR REPLACE FUNCTION get_test_average(in_test_id INTEGER)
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
        WHERE a.test_id = in_test_id
          AND a.percentage_result IS NOT NULL
    ) att
    JOIN LATERAL get_result_by_student(in_test_id, att.student_id) r ON TRUE;
END;
$$ LANGUAGE plpgsql;


CREATE OR REPLACE FUNCTION get_test_average_by_group(
    in_test_id INTEGER,
    in_group_id INTEGER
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
    FROM get_results_by_group(in_test_id, in_group_id) r;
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


CREATE OR REPLACE FUNCTION get_student_current_semester(p_student_id INTEGER)
RETURNS INTEGER AS $$
DECLARE
    v_start_year INTEGER;
    v_year_diff INTEGER;
    v_sem_within_year INTEGER;
    v_current_semester INTEGER;
BEGIN
    SELECT g.start_year
    INTO v_start_year
    FROM students_data sd
    JOIN groups g ON g.id = sd.group_id
    WHERE sd.user_id = p_student_id;

    IF EXTRACT(MONTH FROM current_date) >= 9 THEN
        v_year_diff := EXTRACT(YEAR FROM current_date) - v_start_year;
    ELSE
        v_year_diff := EXTRACT(YEAR FROM current_date) - v_start_year - 1;
    END IF;

    IF EXTRACT(MONTH FROM current_date) BETWEEN 9 AND 12
       OR EXTRACT(MONTH FROM current_date) = 1 THEN
        v_current_semester := v_year_diff * 2 + 1;
    ELSE
        v_current_semester := v_year_diff * 2 + 2;
    END IF;

    RETURN v_current_semester;
END;
$$ LANGUAGE plpgsql;


CREATE OR REPLACE FUNCTION get_student_courses_for_semester(
    p_student_id INTEGER,
    p_semester INTEGER
)
RETURNS SETOF courses AS $$
BEGIN
    RETURN QUERY
    SELECT c.*
    FROM students_data sd
    JOIN courses_groups cg ON cg.group_id = sd.group_id
    JOIN courses c ON c.id = cg.course_id
    WHERE sd.user_id = p_student_id
      AND c.semester_number = p_semester;
END;
$$ LANGUAGE plpgsql STABLE;
