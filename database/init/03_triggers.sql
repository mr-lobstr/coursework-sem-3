CREATE OR REPLACE FUNCTION check_test_time()
RETURNS TRIGGER AS $$
BEGIN
    IF NEW.available_from >= NEW.available_until THEN
        RAISE EXCEPTION USING
            ERRCODE = 'P1001',
            MESSAGE = 'Время начала теста должно быть раньше времени конца';
    END IF;
    RETURN NEW;
END;
$$ LANGUAGE plpgsql;

CREATE TRIGGER trg_check_test_time
BEFORE INSERT OR UPDATE ON tests
FOR EACH ROW
EXECUTE FUNCTION check_test_time();


CREATE OR REPLACE FUNCTION check_attempt_time()
RETURNS TRIGGER AS $$
BEGIN
    IF NEW.finish IS NOT NULL AND NEW.start >= NEW.finish THEN
        RAISE EXCEPTION USING
            ERRCODE = 'P1002',
            MESSAGE = 'Время начала попытки должно быть раньше времени завершения';
    END IF;
    RETURN NEW;
END;
$$ LANGUAGE plpgsql;

CREATE TRIGGER trg_check_attempt_time
BEFORE INSERT OR UPDATE ON attempts
FOR EACH ROW
EXECUTE FUNCTION check_attempt_time();


CREATE OR REPLACE FUNCTION set_attempt_number_and_check_limit()
RETURNS TRIGGER AS $$
DECLARE
    limit_val INTEGER;
    attempt_stats RECORD;
BEGIN
    SELECT attempts_limit INTO limit_val
    FROM tests
    WHERE id = NEW.test_id;

    SELECT 
        COUNT(*) FILTER (WHERE finish IS NULL) AS unfinished_cnt,
        COALESCE(COUNT(*), 0) AS attempts_cnt
    INTO attempt_stats
    FROM attempts
    WHERE test_id = NEW.test_id
      AND student_id = NEW.student_id;

    IF attempt_stats.unfinished_cnt > 0 THEN
        RAISE EXCEPTION USING
            ERRCODE = 'P1006',
            MESSAGE = format(
                'Невозможно начать новую попытку пока не завершена предыдущая'
            );
    END IF;

    IF attempts_cnt >= limit_val THEN
        RAISE EXCEPTION USING
            ERRCODE = 'P1003',
            MESSAGE = format(
                'Превышено максимальное количество попыток (%s).'
              , limit_val
            );
    END IF;

    RETURN NEW;
END;
$$ LANGUAGE plpgsql;

CREATE TRIGGER trg_attempt_number
BEFORE INSERT ON attempts
FOR EACH ROW
EXECUTE FUNCTION set_attempt_number_and_check_limit();


CREATE OR REPLACE FUNCTION check_student_access_to_test()
RETURNS TRIGGER AS $$
DECLARE
    test_course_id INTEGER;
    student_group_id INTEGER;
    allowed_group INTEGER;
BEGIN
    SELECT course_id INTO test_course_id
    FROM tests
    WHERE id = NEW.test_id;

    SELECT group_id INTO student_group_id
    FROM students_data
    WHERE user_id = NEW.student_id;

    SELECT id INTO allowed_group
    FROM get_groups_by_course(test_course_id)
    WHERE id = student_group_id;

    IF allowed_group IS NULL THEN
        RAISE EXCEPTION USING
            ERRCODE = 'P1004',
            MESSAGE = 'Группа студента не допущена к этому тесту';
    END IF;

    RETURN NEW;
END;
$$ LANGUAGE plpgsql;

CREATE TRIGGER trg_check_student_access
BEFORE INSERT ON attempts
FOR EACH ROW
EXECUTE FUNCTION check_student_access_to_test();


CREATE OR REPLACE FUNCTION update_test_max_points_on_question_change()
RETURNS TRIGGER AS $$
BEGIN
    IF TG_OP = 'INSERT' THEN
        UPDATE tests
        SET max_points = max_points + NEW.max_points
        WHERE id = NEW.test_id;

        RETURN NEW;
    END IF;

    IF TG_OP = 'DELETE' THEN
        UPDATE tests
        SET max_points = max_points - OLD.max_points
        WHERE id = OLD.test_id;

        RETURN OLD;
    END IF;

    RETURN NULL;
END;
$$ LANGUAGE plpgsql;

CREATE TRIGGER trg_question_insert
AFTER INSERT ON questions
FOR EACH ROW
EXECUTE FUNCTION update_test_max_points_on_question_change();

CREATE TRIGGER trg_question_delete
AFTER DELETE ON questions
FOR EACH ROW
EXECUTE FUNCTION update_test_max_points_on_question_change();


CREATE OR REPLACE FUNCTION update_test_max_points_on_question_update()
RETURNS TRIGGER AS $$
BEGIN
    IF NEW.max_points <> OLD.max_points THEN
        UPDATE tests
        SET max_points = max_points + (NEW.max_points - OLD.max_points)
        WHERE id = NEW.test_id;
    END IF;

    RETURN NEW;
END;
$$ LANGUAGE plpgsql;

CREATE TRIGGER trg_question_update_points
AFTER UPDATE OF max_points ON questions
FOR EACH ROW
EXECUTE FUNCTION update_test_max_points_on_question_update();


CREATE OR REPLACE FUNCTION recalc_answers_results_on_question_update()
RETURNS TRIGGER AS $$
BEGIN
    IF NEW.max_points = OLD.max_points THEN
        RETURN NEW;
    END IF;

    UPDATE answers_results ar
    SET points = ROUND(ar.percentage * NEW.max_points, 2)
    WHERE ar.answer_id IN (
        SELECT id FROM answers WHERE question_id = NEW.id
    );

    RETURN NEW;
END;
$$ LANGUAGE plpgsql;
