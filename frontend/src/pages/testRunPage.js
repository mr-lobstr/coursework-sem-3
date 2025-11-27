import { useEffect, useState, useMemo } from "react";
import { useParams, useNavigate, useBlocker } from "react-router-dom";
import { ChevronLeft, ChevronRight } from "lucide-react";

import { getTestById } from "../api/tests";
import { createAttempt, sendAnswers } from "../api/attempts";

import ErrorMessage from "../components/errorMessage";

import "../panels-styles/questionPanels.css";
import "../pages-styles/testRunPage.css"

export default function TestRunPage() {
    const { course_id, test_id } = useParams();
    const navigate = useNavigate();

    const [test, setTest] = useState(null);
    const [questions, setQuestions] = useState([]);
    const [answers, setAnswers] = useState([]);

    const [activeIndex, setActiveIndex] = useState(0);
    const [timeLeftSec, setTimeLeftSec] = useState(null);
    const [confirmFinish, setConfirmFinish] = useState(false);
    const [unansweredCount, setUnansweredCount] = useState(0);

    const [loading, setLoading] = useState(true);
    const [error, setError] = useState(null);

    useEffect(() => {
        const handler = (e) => {
            e.preventDefault();
            e.returnValue = "";
        };
        window.addEventListener("beforeunload", handler);

        return () => window.removeEventListener("beforeunload", handler);
    }, []);



    useEffect(() => {
        const startAttempt = async () => {
            setLoading(true);

            try {
                const t = await getTestById(test_id);
                setTest(t);

                const attempt = await createAttempt(course_id, test_id);
                const normalized = (attempt.questions || []).map(q => ({
                    ...q,
                    specification: normalizeSpec(q.specification)
                }));

                const ordered = buildOrderedQuestions(normalized);
                setQuestions(ordered);

                const preparedAnswers = ordered.map(q => ({
                    question_id: q.id,
                    attempt_id: attempt.id,
                    answer: []
                }));
                setAnswers(preparedAnswers);

                const totalSec = t.duration_limit * 60;
                setTimeLeftSec(totalSec > 0 ? totalSec : null);

                setError(null);
            } catch (e) {
                console.error(e);
                setError("Не удалось начать попытку теста");
            } finally {
                setLoading(false);
            }
        };

        startAttempt();
    }, [course_id, test_id]);

    useEffect(() => {
        if (timeLeftSec <= 0 || timeLeftSec === null) {
            finishConfirmed();
            return;
        }

        const timer = setInterval(() => {
            setTimeLeftSec(prev => (prev !== null ? prev - 1 : prev));
        }, 1000);

        return () => clearInterval(timer);
    }, [timeLeftSec]);


    const active = questions[activeIndex] || null;

    const formattedTime = useMemo(() => {
        const m = Math.floor(timeLeftSec / 60);
        const s = timeLeftSec % 60;
        return `${m}:${s.toString().padStart(2, "0")}`;
    }, [timeLeftSec]);

    const updateAnswer = (qIndex, choiceIndex) => {
        setAnswers(prev => {
            const next = [...prev];
            const current = next[qIndex];
            if (!current) return prev;

            let arr = Array.isArray(current.answer) ? [...current.answer] : [];

            if (arr.includes(choiceIndex)) {
                arr = arr.filter(x => x !== choiceIndex);
            } else {
                arr.push(choiceIndex);
            }

            next[qIndex] = {
                ...current,
                answer: arr
            };

            return next;
        });
    };

    const handleFinish = () => {
        const unanswered = answers.filter(a => !a.answer || a.answer.length === 0).length;

        setUnansweredCount(unanswered);
        setConfirmFinish(true);
    };

    const finishConfirmed = async () => {
        try {
            await sendAnswers(course_id, test_id, answers);
            window.removeEventListener("beforeunload", () => { });
            navigate(`/teacher-page/courses/${course_id}/tests/${test_id}?tab=test`);
        } catch (e) {
            console.error(e);
            setError("Не удалось отправить ответы");
        }
    };

    if (loading) {
        return (
            <div className="questions-container">
                <div className="questions-empty">Загрузка...</div>
            </div>
        );
    }

    if (error) {
        return (
            <div className="questions-container">
                <ErrorMessage message={error} onClose={() => setError(null)} />
            </div>
        );
    }

    if (!test || !questions.length) {
        return (
            <div className="questions-container">
                <div className="questions-empty">Нет вопросов для этого теста</div>
            </div>
        );
    }


    return (
        <div className="questions-container">

            {/* Верхняя строка */}
            <div className="questions-tiles-row" style={{ alignItems: "center" }}>
                <div className="questions-title-run">{test.name}</div>

                <div className="questions-timer-run">
                    Осталось времени: {formattedTime}
                </div>

                <button
                    className="question-finish-btn"
                    onClick={handleFinish}
                >
                    Завершить попытку
                </button>
            </div>

            <div className="questions-tiles-row">
                <div className="questions-tiles">
                    {questions.map((q, i) => {
                        const hasAnswer = answers[i]?.answer?.length > 0;

                        return (
                            <div
                                key={q.id}
                                className={
                                    "question-tile " +
                                    (hasAnswer ? "tile-fixed" : "tile-floating") +
                                    (i === activeIndex ? " tile-active" : "")
                                }
                                onClick={() => setActiveIndex(i)}
                            >
                                {q.number != null ? q.number : "?"}
                            </div>
                        );
                    })}
                </div>
            </div>

            {active && (
                <div className="question-body">

                    <div className="question-main">
                        <div className="question-text-autosize">
                            {active.text}
                        </div>

                        <div className="question-answers">
                            {active.specification.choice_answers.map((a, i) => {
                                const selected = answers[activeIndex]?.answer?.includes(i);

                                return (
                                    <div
                                        key={i}
                                        className={
                                            "answer-row " +
                                            (selected ? "answer-selected" : "")
                                        }
                                        onClick={() => updateAnswer(activeIndex, i)}
                                    >
                                        {a}
                                    </div>
                                );
                            })}
                        </div>

                        {active.specification.hint && (
                            <div className="question-hint">
                                ({active.specification.hint})
                            </div>
                        )}
                    </div>

                    <div className="question-side">

                        <div className="side-block">
                            <div className="side-label">Баллов:</div>
                            <div className="side-value">{active.max_points}</div>
                        </div>

                        <div className="side-block">
                            <div className="side-label">Штраф:</div>
                            <div className="side-value">
                                {active.specification.minus_for_incorrect ? "да" : "нет"}
                            </div>
                        </div>

                        <div className="side-block">
                            <div className="side-label">Отрицательный результат:</div>
                            <div className="side-value">
                                {active.specification.result_may_negative ? "да" : "нет"}
                            </div>
                        </div>

                        <div className="side-block">
                            <div className="side-label">Ограничение ответов:</div>
                            <div className="side-value">
                                {active.specification.limited_responses ? "да" : "нет"}
                            </div>
                        </div>

                    </div>
                </div>
            )}

            <div className="question-nav-row">
                <button
                    className="question-nav-btn"
                    disabled={activeIndex === 0}
                    onClick={() => setActiveIndex(i => Math.max(0, i - 1))}
                >
                    <ChevronLeft size={18} /> Предыдущий
                </button>

                <button
                    className="question-nav-btn"
                    disabled={activeIndex === questions.length - 1}
                    onClick={() => setActiveIndex(i => Math.min(questions.length - 1, i + 1))}
                >
                    Следующий <ChevronRight size={18} />
                </button>
            </div>

            {confirmFinish && (
                <div className="testrun-overlay">
                    <div className="testrun-confirm-panel">

                        <button className="entity-close" onClick={() => setConfirmFinish(false)}>
                            ×
                        </button>

                        <h2 className="entity-title">Завершить попытку?</h2>

                        {unansweredCount > 0 ? (
                            <p>Остались неотвечённые вопросы: <b>{unansweredCount}</b>.</p>
                        ) : (
                            <p>Вы уверены, что хотите завершить попытку?</p>
                        )}

                        <div className="testrun-buttons">
                            <button
                                className="testrun-btn testrun-cancel"
                                onClick={() => setConfirmFinish(false)}
                            >
                                Отмена
                            </button>

                            <button
                                className="testrun-btn testrun-confirm"
                                onClick={finishConfirmed}
                            >
                                Завершить
                            </button>
                        </div>
                    </div>
                </div>
            )}

        </div>
    );
}

function normalizeSpec(raw) {
    if (!raw) {
        return {
            choice_answers: [],
            hint: "",
            minus_for_incorrect: false,
            result_may_negative: false,
            limited_responses: false,

            hint_mode: null,
            score_mode: null
        };
    }
    try {
        const obj = typeof raw === "string" ? JSON.parse(raw) : raw;
        return {
            choice_answers: Array.isArray(obj.choice_answers) ? obj.choice_answers : [],
            hint: obj.hint || "",
            minus_for_incorrect: !!obj.minus_for_incorrect,
            result_may_negative: !!obj.result_may_negative,
            limited_responses: !!obj.limited_responses,

            hint_mode:
                obj.hint_mode === "manual" || obj.hint_mode === "auto"
                    ? obj.hint_mode
                    : null,

            score_mode:
                obj.score_mode === "manual" || obj.score_mode === "auto"
                    ? obj.score_mode
                    : null
        };
    } catch {
        return {
            choice_answers: [],
            hint: "",
            minus_for_incorrect: false,
            result_may_negative: false,
            limited_responses: false,

            hint_mode: null,
            score_mode: null
        };
    }
}

function buildOrderedQuestions(arr) {
    const numbered = arr
        .filter(q => q.number != null)
        .sort((a, b) => a.number - b.number);

    const unnumbered = arr.filter(q => q.number == null);
    shuffleArray(unnumbered);

    const maxNumber = numbered.length
        ? Math.max(...numbered.map(q => q.number))
        : 0;

    const result = [];

    for (let num = 1; num <= maxNumber; num++) {
        const q = numbered.find(x => x.number === num);
        if (q) {
            result.push(q);
        } else if (unnumbered.length) {
            result.push(unnumbered.shift());
        }
    }

    return [...result, ...unnumbered];
}

function shuffleArray(a) {
    for (let i = a.length - 1; i > 0; i--) {
        const j = Math.floor(Math.random() * (i + 1));
        [a[i], a[j]] = [a[j], a[i]];
    }
}
