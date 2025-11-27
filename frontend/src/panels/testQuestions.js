import { useEffect, useState } from "react";
import ErrorMessage from "../components/errorMessage";

import {
    getQuestionsByTest,
    createQuestion,
    updateQuestion,
    deleteQuestion,
    reorderQuestions
} from "../api/questions";

import QuestionEditPanel from "../panels/questionEdit";
import { ChevronUp, ChevronDown } from "lucide-react";

import "../panels-styles/testQuestions.css";

export default function TestQuestions({ courseId, testId, testName, canEdit }) {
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
            setActiveIndex(sorted.length ? 0 : 0);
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
        if (newIndex !== -1) setActiveIndex(newIndex);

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
                onClick={() => setActiveIndex(index)}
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

            {/* ==== ТАЙЛЫ ==== */}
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

                    {/* ===== ЛЕВАЯ ЧАСТЬ ===== */}
                    <div className="question-main">
                        <div className="question-text-autosize">{active.text}</div>

                        <div className="question-answers">
                            {active.specification.choice_answers.map((a, i) => (
                                <div
                                    key={i}
                                    className={
                                        "answer-row " +
                                        (active.right_answer.includes(i)
                                            ? "answer-correct"
                                            : "")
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

                                {/* ПЕРВАЯ СТРОКА */}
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
                                                <ChevronUp size={16}/>
                                            </button>

                                            <button onClick={moveDown} className="question-move-btn">
                                                <ChevronDown size={16}/>
                                            </button>
                                        </>
                                    )}
                                </div>

                                {/* ВТОРАЯ СТРОКА */}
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

                    {/* ===== ПРАВАЯ КОЛОНКА ===== */}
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
                            <div className="side-label">Всё или ничего:</div>
                            <div className="side-value">
                                {active.specification.all_or_nothing ? "да" : "нет"}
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


/* ==== HELPERS ==== */
function normalizeSpec(raw) {
    console.log('raw', raw)
    if (!raw) {
        return {
            choice_answers: [],
            hint: "",
            minus_for_incorrect: false,
            result_may_negative: false,
            limited_responses: false
        };
    }
    try {
        const obj = typeof raw === "string" ? JSON.parse(raw) : raw;
        return {
            choice_answers: Array.isArray(obj.choice_answers) ? obj.choice_answers : [],
            hint: obj.hint || "",
            minus_for_incorrect: !!obj.minus_for_incorrect,
            result_may_negative: !!obj.result_may_negative,
            limited_responses: !!obj.limited_responses
        };
    } catch {
        return {
            choice_answers: [],
            hint: "",
            minus_for_incorrect: false,
            result_may_negative: false,
            limited_responses: false
        };
    }
}

function normalizeRight(raw) {
    if (!raw) return [];
    if (typeof raw === "string") {
        try {
            const parsed = JSON.parse(raw);
            return Array.isArray(parsed) ? parsed : [];
        } catch {
            return [];
        }
    }
    return Array.isArray(raw) ? raw : [];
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
