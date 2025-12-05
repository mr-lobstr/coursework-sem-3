import { createApi } from "./api";

const api = createApi();


export const getQuestionsByTest = async (courseId, testId) => {
    try {
        const res = await api.get(
            `/courses/${courseId}/tests/${testId}/questions`
        );
        return res.data;
    } catch (err) {
        console.error(`Ошибка при загрузке вопросов теста ${testId}:`, err.message);
        throw new Error("Не удалось загрузить вопросы теста");
    }
};


export const getQuestionById = async (courseId, testId, questionId) => {
    try {
        const res = await api.get(
            `/courses/${courseId}/tests/${testId}/questions/${questionId}`
        );
        return res.data;
    } catch (err) {
        console.error(
            `Ошибка при загрузке вопроса ${questionId} теста ${testId}:`,
            err.message
        );
        throw new Error("Не удалось загрузить вопрос");
    }
};


export const createQuestion = async (courseId, testId, questionData) => {
    try {
        const res = await api.post(
            `/courses/${courseId}/tests/${testId}/questions`,
            questionData
        );
        return res.data;
    } catch (err) {
        console.error("Ошибка при создании вопроса:", err.message);
        throw new Error("Не удалось создать вопрос");
    }
};


export const updateQuestion = async (courseId, testId, questionId, questionData) => {
    try {
        const res = await api.put(
            `/courses/${courseId}/tests/${testId}/questions/${questionId}`,
            questionData
        );
        return res.data;
    } catch (err) {
        console.error(`Ошибка при обновлении вопроса ${questionId}:`, err.message);
        throw new Error("Не удалось обновить вопрос");
    }
};


export const deleteQuestion = async (courseId, testId, questionId, cascade = "no") => {
    try {
        await api.delete(
            `/courses/${courseId}/tests/${testId}/questions/${questionId}?cascade=${cascade}`
        );
    } catch (err) {
        console.error(`Ошибка при удалении вопроса ${questionId}:`, err.message);
        throw new Error("Не удалось удалить вопрос");
    }
};


export const reorderQuestions = async (courseId, testId, orderArray) => {
    try {
        await api.post(
            `/courses/${courseId}/tests/${testId}/questions/order`,
            orderArray
        );
    } catch (err) {
        console.error(
            `Ошибка при обновлении порядка вопросов теста ${testId}:`,
            err.message
        );
        throw new Error("Не удалось изменить порядок вопросов");
    }
};
