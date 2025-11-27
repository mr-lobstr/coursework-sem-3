// src/panels/questionEdit.js
import { useState, useEffect, useRef } from "react";
import { X } from "lucide-react";
import ErrorMessage from "../components/errorMessage";

import "../panels-styles/questionEdit.css";

export default function QuestionEdit({
    mode,
    question,
    onSave,
    onCancel
}) {
    /* ==== INITIAL VALUES ==== */
    const initialSpec = normalizeSpec(question?.specification);
    console.log('22222222', initialSpec)
    const initialRight = normalizeRight(question?.right_answer);

    const [text, setText] = useState(question?.text || "");

    /* Подсказка */
    const [hintMode, setHintMode] = useState(
        initialSpec.hint ? "manual" : "auto"
    );
    const [hint, setHint] = useState(initialSpec.hint || "");

    /* Подсчёт баллов */
    const [scoreMode, setScoreMode] = useState("auto");
    const [manualScore, setManualScore] = useState(question?.max_points ?? 1);

    /* Опции */
    const [minusIncorrect, setMinusIncorrect] = useState(initialSpec.minus_for_incorrect);
    const [resultMayNegative, setResultMayNegative] = useState(initialSpec.result_may_negative);
    const [limitedResponses, setLimitedResponses] = useState(initialSpec.limited_responses);

    /* Ответы */
    const [answers, setAnswers] = useState(
        initialSpec.choice_answers.length ? initialSpec.choice_answers : [""]
    );
    const [rightAnswers, setRightAnswers] = useState(initialRight);

    /* Ошибка */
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

    /* ==== ANSWERS ==== */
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

    /* ==== AUTO HINT ==== */
    const autoHint = () => {
        const count = rightAnswers.length;
        if (count === 0) return "выберите ответ";
        if (count === 1) return "один правильный ответ";
        if (count === 2) return "два правильных ответа";
        return "несколько правильных ответов";
    };

    /* ==== SAVE ==== */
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
            limited_responses: limitedResponses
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

                {/* ERROR */}
                {error && (
                    <ErrorMessage
                        message={error}
                        onClose={() => setError("")}
                    />
                )}

                {/* HEADER */}
                <div className="qp-header">
                    <h2>{mode === "create" ? "Добавить вопрос" : "Редактировать вопрос"}</h2>
                    <button className="qp-close" onClick={onCancel}>×</button>
                </div>

                {/* ТЕКСТ ВОПРОСА */}
                <label className="qp-label">Текст вопроса</label>
                <textarea
                    className="qp-input qp-textarea"
                    value={text}
                    onChange={(e) => {
                        setText(e.target.value);
                        autoResize(e.target);
                    }}
                />

                {/* ВЕРХНИЙ ДВУХКОЛОНОЧНЫЙ БЛОК (как было) */}
                <div className="qp-two-cols">

                    {/* LEFT COLUMN */}
                    <div className="qp-col">

                        {/* Подсказка — режим */}
                        <label className="qp-label qp-label-tight">Ввод подсказки</label>
                        <select
                            className="qp-input"
                            value={hintMode}
                            onChange={(e) => setHintMode(e.target.value)}
                        >
                            <option value="manual">Автоматически</option>
                            <option value="auto">Вручную</option>
                        </select>

                        {/* Подсчёт баллов — режим */}
                        <label className="qp-label qp-label-tight">Подсчёт баллов</label>
                        <select
                            className="qp-input"
                            value={scoreMode}
                            onChange={(e) => setScoreMode(e.target.value)}
                        >
                            <option value="manual">Автоматически</option>
                            <option value="auto">Вручную</option>
                        </select>

                    </div>

                    {/* RIGHT COLUMN */}
                    <div className="qp-col">

                        {/* Поле подсказки */}
                        <label className="qp-label qp-label-tight">Текст подсказки</label>
                        <input
                            type="text"
                            className="qp-input"
                            disabled={hintMode === "auto"}
                            value={hintMode === "auto" ? autoHint() : hint}
                            onChange={(e) => setHint(e.target.value)}
                        />

                        {/* Поле баллов */}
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

                {/* ОПЦИИ — отдельный блок, 3 строки */}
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

                {/* ВАРИАНТЫ ОТВЕТА */}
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
                            {/* чекбокс */}
                            <input
                                type="checkbox"
                                className="qp-check"
                                checked={rightAnswers.includes(i)}
                                onChange={() => toggleRight(i)}
                            />

                            {/* текст варианта */}
                            <textarea
                                ref={(el) => (answersRefs.current[i] = el)}
                                className="qp-answer-text"
                                value={a}
                                onChange={(e) => updateAnswer(i, e.target.value)}
                                rows={1}
                                onInput={(e) => autoResize(e.target)}
                            />

                            {/* удалить */}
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

                {/* SAVE */}
                <div className="qp-actions">
                    <button className="qp-save" onClick={handleSave}>
                        Сохранить
                    </button>
                </div>

            </div>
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
    try {
        return typeof raw === "string" ? JSON.parse(raw) : raw;
    } catch {
        return [];
    }
}
