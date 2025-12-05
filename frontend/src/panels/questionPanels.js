import { useEffect, useState, useRef } from "react";
import ErrorMessage from "../components/errorMessage";

import {
    getQuestionsByTest,
    createQuestion,
    updateQuestion,
    deleteQuestion,
    reorderQuestions
} from "../api/questions";

import { ChevronUp, ChevronDown, X } from "lucide-react";

import "../panels-styles/questionPanels.css";


export function TestQuestions({ courseId, testId, testName, canEdit }) {
    const [questions, setQuestions] = useState([]);
    const [activeIndex, setActiveIndex] = useState(0);

    const [loading, setLoading] = useState(true);
    const [error, setError] = useState(null);

    const [panelMode, setPanelMode] = useState(null);
    const [panelQuestion, setPanelQuestion] = useState(null);

    const [confirmCascadeDelete, setConfirmCascadeDelete] = useState(false);
    const [deleteLoading, setDeleteLoading] = useState(false);

    useEffect(() => {
        loadQuestions();
    }, [testId, courseId]);

    const setActive = (index = null) => {
        if (index !==  null) {
            localStorage.setItem('active_question', index);
            setActiveIndex(index);
        } else {
            const stored = localStorage.getItem('active_question');
            setActiveIndex(stored ? JSON.parse(stored) : 0);
        }
    };

    const loadQuestions = async () => {
        setLoading(true);
        try {
            const data = await getQuestionsByTest(courseId, testId);

            const normalized = (data || []).map(q => ({
                ...q,
                specification: normalizeSpec(q.specification),
                right_answer: normalizeRight(q.right_answer),
                number: q.number
            }));

            const sorted = sortQuestions(normalized);
            setQuestions(sorted);
            setActive();
            setError(null);
        } catch (e) {
            console.error(e);
            setError("Не удалось загрузить вопросы");
        } finally {
            setLoading(false);
        }
    };

    const active = questions[activeIndex] || null;

    const syncOrder = async (arr) => {
        const payload = arr.map(q => ({
            question_id: q.id,
            number: q.number
        }));

        try {
            await reorderQuestions(courseId, testId, payload);
        } catch (e) {
            console.error("Ошибка reorder:", e);
        }
    };

    const updateOrder = async (newList) => {
        const sorted = sortQuestions(newList);
        setQuestions(sorted);

        const id = active?.id;
        const newIndex = sorted.findIndex(q => q.id === id);
        if (newIndex !== -1) setActive(newIndex);

        await syncOrder(sorted);
    };

    const handleAdd = () => {
        if (!canEdit) return;
        setPanelMode("create");
        setPanelQuestion(null);
    };

    const handleEdit = () => {
        if (!canEdit || !active) return;
        setPanelMode("edit");
        setPanelQuestion(active);
    };

    const handlePanelSave = async (data) => {
        try {
            if (panelMode === "create") {
                await createQuestion(courseId, testId, {
                    ...data,
                    test_id: testId
                });
                setActive(questions.length);
            } else if (panelMode === "edit") {
                await updateQuestion(
                    courseId,
                    testId,
                    panelQuestion.id,
                    { ...data, test_id: panelQuestion.test_id }
                );
            }

            setPanelMode(null);
            setPanelQuestion(null);
            await loadQuestions();
        } catch (e) {
            console.error(e);
            setError("Не удалось сохранить вопрос");
        }
    };

    const handleDelete = async () => {
        if (!active || !canEdit) return;

        try {
            await deleteQuestion(courseId, testId, active.id, "no");
            await loadQuestions();
        } catch (e) {
            setConfirmCascadeDelete(true);
        }
    };

    const handleConfirmCascade = async () => {
        if (!active) return;

        setDeleteLoading(true);

        try {
            await deleteQuestion(courseId, testId, active.id, "yes");
            setConfirmCascadeDelete(false);
            await loadQuestions();
        } catch (e) {
            setError("Не удалось удалить вопрос");
        } finally {
            setDeleteLoading(false);
        }
    };

    const toggleHasNumber = async () => {
        if (!active || !canEdit) return;

        const list = [...questions];
        const q = list[activeIndex];

        const currentlyNumbered = q.number != null;

        if (!currentlyNumbered) {
            const maxNum = getNumbered(list).length;
            q.number = maxNum + 1;

        } else {
            const oldNumber = q.number;
            q.number = null;

            list.forEach(item => {
                if (item.number != null && item.number > oldNumber) {
                    item.number = item.number - 1;
                }
            });
        }

        await updateOrder(list);
    };

    const moveUp = async () => {
        if (!active) return;

        const list = [...questions];
        const numbered = getNumbered(list);
        const q = active;

        if (q.number == null) return;

        const idx = numbered.findIndex(x => x.id === q.id);
        if (idx <= 0) return;

        const prevQ = numbered[idx - 1];

        const tmp = q.number;
        q.number = prevQ.number;
        prevQ.number = tmp;

        await updateOrder(list);
    };

    const moveDown = async () => {
        if (!active) return;

        const list = [...questions];
        const numbered = getNumbered(list);
        const q = active;

        if (q.number == null) return;

        const idx = numbered.findIndex(x => x.id === q.id);
        if (idx === numbered.length - 1) return;

        const nextQ = numbered[idx + 1];

        const tmp = q.number;
        q.number = nextQ.number;
        nextQ.number = tmp;

        await updateOrder(list);
    };

    const renderTile = (q, index) => {
        const isNumbered = q.number != null;
        const label = isNumbered ? q.number : `${index + 1}?`;

        return (
            <div
                key={q.id}
                className={
                    "question-tile " +
                    (isNumbered ? "tile-fixed" : "tile-floating") +
                    (index === activeIndex ? " tile-active" : "")
                }
                onClick={() => setActive(index)}
            >
                {label}
            </div>
        );
    };

    if (loading) {
        return (
            <div className="questions-container">
                <div className="questions-empty">Загрузка вопросов...</div>
            </div>
        );
    }



    return (
        <div className="questions-container">

            {error && <ErrorMessage message={error} onClose={() => setError(null)} />}

            <div className="questions-tiles-row">
                {canEdit && (
                    <div className="questions-add-circle" onClick={handleAdd}>+</div>
                )}

                <div className="questions-tiles">
                    {questions.map((q, i) => renderTile(q, i))}
                </div>
            </div>

            {active && (
                <div className="question-body">

                    <div className="question-main">
                        <div className="question-text-autosize">{active.text}</div>

                        <div className="question-answers">
                            {active.specification.choice_answers.map((a, i) => (
                                <div
                                    key={i}
                                    className={
                                        active.right_answer.includes(i)
                                            ? "answer-correct"
                                            : "answer-row"
                                    }
                                >
                                    {a}
                                </div>
                            ))}
                        </div>

                        {active.specification.hint && (
                            <div className="question-hint">({active.specification.hint})</div>
                        )}

                        {canEdit && (
                            <div className="question-number-block">

                                <div className="question-number-row">
                                    <span>Порядковый номер:</span>

                                    <input
                                        type="checkbox"
                                        checked={active.number != null}
                                        onChange={toggleHasNumber}
                                    />

                                    {active.number != null && (
                                        <span className="question-number-value">{active.number}</span>
                                    )}

                                    {active.number != null && (
                                        <>
                                            <button onClick={moveUp} className="question-move-btn">
                                                <ChevronUp size={16} />
                                            </button>

                                            <button onClick={moveDown} className="question-move-btn">
                                                <ChevronDown size={16} />
                                            </button>
                                        </>
                                    )}
                                </div>

                                <div className="question-actions-inline question-actions-under">
                                    <button onClick={handleEdit} className="question-edit-btn">
                                        Редактировать
                                    </button>
                                    <button onClick={handleDelete} className="question-delete-btn">
                                        Удалить
                                    </button>
                                </div>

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

            {panelMode && (
                <QuestionEditPanel
                    mode={panelMode}
                    question={panelQuestion}
                    onSave={handlePanelSave}
                    onCancel={() => {
                        setPanelMode(null);
                        setPanelQuestion(null);
                    }}
                />
            )}

            {confirmCascadeDelete && (
                <div className="qdel-overlay">
                    <div className="qdel-panel">
                        <h3 className="qdel-title">Удалить вопрос вместе с данными?</h3>
                        <p className="qdel-message">
                            С этим вопросом связаны результаты. Удалить полностью?
                        </p>
                        <div className="qdel-actions">
                            <button
                                className="qdel-btn qdel-confirm"
                                onClick={handleConfirmCascade}
                                disabled={deleteLoading}
                            >
                                Да
                            </button>
                            <button
                                className="qdel-btn qdel-cancel"
                                onClick={() => setConfirmCascadeDelete(false)}
                                disabled={deleteLoading}
                            >
                                Нет
                            </button>
                        </div>
                    </div>
                </div>
            )}
        </div>
    );
}


function QuestionEditPanel({
    mode,
    question,
    onSave,
    onCancel
}) {
    const initialSpec = normalizeSpec(question?.specification);
    const initialRight = normalizeRight(question?.right_answer);

    const [text, setText] = useState(question?.text || "");

    const [hintMode, setHintMode] = useState(
        initialSpec.hint_mode ??
        (initialSpec.hint ? "manual" : "auto")
    );
    const [hint, setHint] = useState(initialSpec.hint || "");

    const [scoreMode, setScoreMode] = useState(
        initialSpec.score_mode ?? "auto"
    );
    const [manualScore, setManualScore] = useState(question?.max_points ?? 1);

    const [minusIncorrect, setMinusIncorrect] = useState(initialSpec.minus_for_incorrect);
    const [resultMayNegative, setResultMayNegative] = useState(initialSpec.result_may_negative);
    const [limitedResponses, setLimitedResponses] = useState(initialSpec.limited_responses);

    const [answers, setAnswers] = useState(
        initialSpec.choice_answers.length ? initialSpec.choice_answers : [""]
    );
    const [rightAnswers, setRightAnswers] = useState(initialRight);

    const [error, setError] = useState("");

    const answersRefs = useRef([]);

    const autoResize = (el) => {
        if (!el) return;
        el.style.height = "auto";
        el.style.height = el.scrollHeight + "px";
    };

    useEffect(() => {
        answersRefs.current.forEach(autoResize);
    }, []);

    const updateAnswer = (i, val) => {
        const arr = [...answers];
        arr[i] = val;
        setAnswers(arr);
        autoResize(answersRefs.current[i]);
    };

    const addAnswer = () => {
        setAnswers(prev => [...prev, ""]);
        setTimeout(() => {
            const el = answersRefs.current[answers.length];
            if (el) autoResize(el);
        }, 50);
    };

    const removeAnswer = (i) => {
        if (answers.length === 1) return;

        const arr = [...answers];
        arr.splice(i, 1);
        setAnswers(arr);

        setRightAnswers(prev =>
            prev
                .filter(x => x !== i)
                .map(x => (x > i ? x - 1 : x))
        );
    };

    const toggleRight = (i) => {
        setRightAnswers(prev =>
            prev.includes(i)
                ? prev.filter(x => x !== i)
                : [...prev, i]
        );
    };

    const autoHint = () => {
        const count = rightAnswers.length;
        if (count === 0) return "выберите ответ";
        if (count === 1) return "один правильный ответ";
        if (count === 2) return "два правильных ответа";
        return "несколько правильных ответов";
    };

    const handleSave = () => {
        if (!rightAnswers.length) {
            setError("Хотя бы один правильный ответ обязателен");
            return;
        }

        const specification = {
            choice_answers: answers,
            hint: hintMode === "auto" ? autoHint() : (hint || ""),
            minus_for_incorrect: minusIncorrect,
            result_may_negative: resultMayNegative,
            limited_responses: limitedResponses,

            hint_mode: hintMode,
            score_mode: scoreMode
        };

        const payload = {
            type_id: question?.type_id ?? 1,
            test_id: question?.test_id,
            text: text.trim(),
            max_points:
                scoreMode === "auto" ? rightAnswers.length : Number(manualScore),
            specification,
            right_answer: rightAnswers
        };

        onSave(payload);
    };

    return (
        <div className="qp-overlay">
            <div className="qp-panel">

                {error && (
                    <ErrorMessage
                        message={error}
                        onClose={() => setError("")}
                    />
                )}

                <div className="qp-header">
                    <h2>{mode === "create" ? "Добавить вопрос" : "Редактировать вопрос"}</h2>
                    <button className="qp-close" onClick={onCancel}>×</button>
                </div>

                <label className="qp-label">Текст вопроса</label>
                <textarea
                    className="qp-input qp-textarea"
                    value={text}
                    onChange={(e) => {
                        setText(e.target.value);
                        autoResize(e.target);
                    }}
                />

                <div className="qp-two-cols">

                    <div className="qp-col">

                        <label className="qp-label qp-label-tight">Ввод подсказки</label>
                        <select
                            className="qp-input"
                            value={hintMode}
                            onChange={(e) => setHintMode(e.target.value)}
                        >
                            <option value="auto">Автоматически</option>
                            <option value="manual">Вручную</option>
                        </select>

                        <label className="qp-label qp-label-tight">Подсчёт баллов</label>
                        <select
                            className="qp-input"
                            value={scoreMode}
                            onChange={(e) => setScoreMode(e.target.value)}
                        >
                            <option value="auto">Автоматически</option>
                            <option value="manual">Вручную</option>
                        </select>

                    </div>

                    <div className="qp-col">

                        <label className="qp-label qp-label-tight">Текст подсказки</label>
                        <input
                            type="text"
                            className="qp-input"
                            disabled={hintMode === "auto"}
                            value={hintMode === "auto" ? autoHint() : hint}
                            onChange={(e) => setHint(e.target.value)}
                        />

                        <label className="qp-label qp-label-tight">Баллы за вопрос</label>
                        <input
                            type="number"
                            min="1"
                            className="qp-input"
                            disabled={scoreMode === "auto"}
                            value={scoreMode === "auto" ? rightAnswers.length : manualScore}
                            onChange={(e) => setManualScore(e.target.value)}
                        />

                    </div>
                </div>

                <label className="qp-label">Опции</label>

                <label className="qp-flag">
                    <input
                        type="checkbox"
                        className="qp-check-flag"
                        checked={resultMayNegative}
                        onChange={(e) => setResultMayNegative(e.target.checked)}
                    />
                    Результат может быть отрицательным
                </label>

                <label className="qp-flag">
                    <input
                        type="checkbox"
                        className="qp-check-flag"
                        checked={minusIncorrect}
                        onChange={(e) => setMinusIncorrect(e.target.checked)}
                    />
                    Штраф за неправильный ответ
                </label>

                <label className="qp-flag">
                    <input
                        type="checkbox"
                        className="qp-check-flag"
                        checked={limitedResponses}
                        onChange={(e) => setLimitedResponses(e.target.checked)}
                    />
                    Ограничение количества ответов
                </label>

                <label className="qp-label">Варианты ответа</label>

                <div className="qp-answers">
                    {answers.map((a, i) => (
                        <div
                            key={i}
                            className={
                                "qp-answer-card " +
                                (rightAnswers.includes(i) ? "qp-answer-correct" : "")
                            }
                        >
                            <input
                                type="checkbox"
                                className="qp-check"
                                checked={rightAnswers.includes(i)}
                                onChange={() => toggleRight(i)}
                            />

                            <textarea
                                ref={(el) => (answersRefs.current[i] = el)}
                                className="qp-answer-text"
                                value={a}
                                onChange={(e) => updateAnswer(i, e.target.value)}
                                rows={1}
                                onInput={(e) => autoResize(e.target)}
                            />

                            <button
                                type="button"
                                className="qp-remove"
                                disabled={answers.length === 1}
                                onClick={() => removeAnswer(i)}
                            >
                                <X size={16} />
                            </button>
                        </div>
                    ))}
                </div>

                <button className="qp-add" onClick={addAnswer}>
                    + Добавить вариант
                </button>

                <div className="qp-actions">
                    <button className="qp-save" onClick={handleSave}>
                        Сохранить
                    </button>
                </div>

            </div>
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

function normalizeRight(raw) {
    if (!raw) return [];

    const toIndexArray = (value) => {
        if (!Array.isArray(value)) return [];
        return value
            .map(v => Number(v))
            .filter(n => Number.isInteger(n) && n >= 0);
    };

    if (typeof raw === "string") {
        try {
            const parsed = JSON.parse(raw);
            return toIndexArray(parsed);
        } catch {
            return [];
        }
    }

    return toIndexArray(raw);
}


function sortQuestions(arr) {
    const copy = [...arr];

    const numbered = copy.filter(q => q.number != null);
    const unnumbered = copy.filter(q => q.number == null);

    numbered.sort((a, b) => a.number - b.number);
    unnumbered.sort((a, b) => a.id - b.id);

    return [...numbered, ...unnumbered];
}

function getNumbered(arr) {
    return arr.filter(x => x.number != null).sort((a, b) => a.number - b.number);
}
