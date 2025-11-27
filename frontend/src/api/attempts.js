import { createApi } from "./api";

const api = createApi();

export const createAttempt = async (courseId, testId, body = {}) => {
    try {
        const res = await api.post(
            `/courses/${courseId}/tests/${testId}/attempts`,
            body
        );
        return res.data;  // новый объект попытки
    } catch (err) {
        console.error("Ошибка создания попытки:", err.message);
        throw new Error("Не удалось создать попытку");
    }
};

export const getAttempt = async (courseId, testId, attemptId) => {
    try {
        const res = await api.get(
            `/courses/${courseId}/tests/${testId}/attempts/${attemptId}`
        );
        return res.data;
    } catch (err) {
        console.error("Ошибка получения попытки:", err.message);
        throw new Error("Не удалось загрузить данные попытки");
    }
};


export const getAttempts = async (courseId, testId, studentId) => {
    try {
        const res = await api.get(
            `/courses/${courseId}/tests/${testId}/students/${studentId}/attempts`
        );
        return res.data;
    } catch (err) {
        console.error("Ошибка получения попыток:", err.message);
        throw new Error("Не удалось загрузить попытки студентов");
    }
};


export const sendAnswers = async (courseId, testId, answers) => {
    try {
        const res = await api.post(
            `/courses/${courseId}/tests/${testId}/answers`,
            answers
        );
        return res.data;
    } catch (err) {
        console.error("Ошибка отправки ответов:", err.message);
        throw new Error("Не удалось отправить ответы");
    }
};
