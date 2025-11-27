import { useEffect, useState } from "react";
import { getAttempts } from "../api/attempts";
import { getStudentResults } from "../api/results";
import "../panels-styles/studentsAttempts.css";

export default function StudentAttemptsPanel({
    courseId,
    testId,
    studentId,
    test
}) {
    const [attempts, setAttempts] = useState([]);
    const [result, setResult] = useState(null);
    const [loading, setLoading] = useState(true);
    const [error, setError] = useState(null);

    const maxPoints = test?.max_points ?? 0;

    useEffect(() => {
        const load = async () => {
            try {
                // Загружаем все попытки
                const attemptsData = await getAttempts(courseId, testId, studentId);
                setAttempts(attemptsData);

                // Загружаем результирующую попытку
                try {
                    const res = await getStudentResults(courseId, testId, studentId);
                    setResult(res);
                } catch {
                    setResult(null);
                }

            } catch (e) {
                console.error(e);
                setError("Не удалось загрузить попытки");
            } finally {
                setLoading(false);
            }
        };

        load();
    }, [courseId, testId, studentId]);

    if (loading) {
        return <div className="sta-panel">Загрузка попыток...</div>;
    }

    if (error) {
        return <div className="sta-panel">{error}</div>;
    }

    if (!attempts.length) {
        return <div className="sta-panel sta-empty">Попыток нет</div>;
    }

    // id результирующей попытки (с backend)
    const resultingId = result?.attempt_id ?? null;

    return (
        <div className="sta-wrapper">
            {attempts.map((att, index) => {
                const pct = Math.round(att.percentage_result);
                const primary = Math.round((pct * maxPoints) / 100);

                const start = new Date(att.start).toLocaleString();
                const finish = att.finish
                    ? new Date(att.finish).toLocaleString()
                    : "(не завершена)";

                const isResult = att.id === resultingId;

                return (
                    <div
                        key={att.id}
                        className={
                            "sta-card" + (isResult ? " sta-highlight" : "")
                        }
                    >
                        <div className="sta-line-row">
                            <span>{index + 1}</span>
                            <span className="sta-dot">•</span>
                            <span>{primary}/{maxPoints}</span>
                            <span className="sta-dot">•</span>
                            <span>{pct}%</span>
                            <span className="sta-dot">•</span>
                            <span>{start} — {finish}</span>
                        </div>
                    </div>
                );
            })}
        </div>
    );
}
