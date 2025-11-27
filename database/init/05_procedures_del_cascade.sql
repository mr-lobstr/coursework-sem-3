CREATE OR REPLACE PROCEDURE user_delete_cascade(p_user_id INTEGER)
    LANGUAGE plpgsql
AS $$
BEGIN
    DELETE FROM answers_results
    WHERE answer_id IN (
        SELECT id FROM answers
        WHERE attempt_id IN (
            SELECT id FROM attempts WHERE student_id = p_user_id
        )
    );

    DELETE FROM answers
    WHERE attempt_id IN (
        SELECT id FROM attempts WHERE student_id = p_user_id
    );

    DELETE FROM attempts WHERE student_id = p_user_id;

    DELETE FROM courses_teachers WHERE teacher_id = p_user_id;

    DELETE FROM tests WHERE author_id = p_user_id;

    DELETE FROM courses WHERE author_id = p_user_id;

    DELETE FROM students_data WHERE user_id = p_user_id;
    DELETE FROM teachers_data WHERE user_id = p_user_id;
    DELETE FROM admins_data  WHERE user_id = p_user_id;

    DELETE FROM users WHERE id = p_user_id;
END;
$$;


CREATE OR REPLACE PROCEDURE subject_delete_cascade(p_subject_id INTEGER)
    LANGUAGE plpgsql
AS $$
DECLARE
    c RECORD;
BEGIN
    FOR c IN
        SELECT id FROM courses WHERE subject_id = p_subject_id
    LOOP
        CALL course_delete_cascade(c.id);
    END LOOP;

    DELETE FROM subjects WHERE id = p_subject_id;
END;
$$;


CREATE OR REPLACE PROCEDURE group_delete_cascade(p_group_id INTEGER)
    LANGUAGE plpgsql
AS $$
BEGIN
    DELETE FROM courses_groups WHERE group_id = p_group_id;
    DELETE FROM students_data  WHERE group_id = p_group_id;

    DELETE FROM groups WHERE id = p_group_id;
END;
$$;


CREATE OR REPLACE PROCEDURE course_delete_cascade(p_course_id INTEGER)
    LANGUAGE plpgsql
AS $$
DECLARE
    t RECORD;
BEGIN
    DELETE FROM courses_groups   WHERE course_id = p_course_id;
    DELETE FROM courses_teachers WHERE course_id = p_course_id;

    FOR t IN
        SELECT id FROM tests WHERE course_id = p_course_id
    LOOP
        CALL test_delete_cascade(t.id);
    END LOOP;

    DELETE FROM courses WHERE id = p_course_id;
END;
$$;


CREATE OR REPLACE PROCEDURE test_delete_cascade(p_test_id INTEGER)
    LANGUAGE plpgsql
AS $$
DECLARE
    q RECORD;
BEGIN
    DELETE FROM answers_results
    WHERE answer_id IN (
        SELECT id FROM answers
        WHERE attempt_id IN (
            SELECT id FROM attempts WHERE test_id = p_test_id
        )
    );

    DELETE FROM answers
    WHERE attempt_id IN (
        SELECT id FROM attempts WHERE test_id = p_test_id
    );

    DELETE FROM attempts WHERE test_id = p_test_id;

    FOR q
        IN SELECT id FROM questions WHERE test_id = p_test_id
    LOOP
        CALL question_delete_cascade(q.id);
    END LOOP;

    DELETE FROM tests WHERE id = p_test_id;
END;
$$;


CREATE OR REPLACE PROCEDURE question_delete_cascade(p_question_id INTEGER)
    LANGUAGE plpgsql
AS $$
BEGIN
    DELETE FROM answers_results
    WHERE answer_id IN (
        SELECT id FROM answers WHERE question_id = p_question_id
    );

    DELETE FROM answers WHERE question_id = p_question_id;

    DELETE FROM questions WHERE id = p_question_id;
END;
$$;
