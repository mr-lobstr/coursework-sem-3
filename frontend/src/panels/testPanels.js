import { useEffect, useState } from 'react';
import { useAuth } from '../context/auth';

import { createTest, updateTest } from '../api/tests';
import { LimitedTextarea } from '../components/limitedInput';
import ErrorMessage from '../components/errorMessage';

import { TeacherViewPanel } from './teacherPanels';
import { StudentAttemptsPanel } from "./studentPanels";

import {
    getGroupResults,
    getGroupAvgResults,
    getTestAvgResults,
    getGroupAvgTime,
    getTestAvgTime
} from "../api/results";

import { getCourseGroups } from "../api/courses";
import { getUserById } from "../api/users";
import { getAttempts } from "../api/attempts";

import {
    CalendarDays,
    Clock,
    Trophy,
    Eye,
    Repeat,
    BadgeCheck
} from 'lucide-react';

import '../panels-styles/entityCommon.css';
import '../panels-styles/entityEdit.css';
import '../panels-styles/testInfo.css';
import "../panels-styles/testResults.css";

export function TestEditPanel({ test, courseId, onClose, onSaved }) {
    const { user } = useAuth();
    const isEdit = !!test;
    const [form, setForm] = useState(() => initForm(test));
    const [error, setError] = useState(null);
    const [saving, setSaving] = useState(false);

    useEffect(() => {
        setForm(initForm(test));
    }, [test?.id]);

    if (!isEdit && !courseId) {
        return (
            <ErrorMessage
                message="Не указан курс для создания теста"
                onClose={onClose}
            />
        );
    }

    const effectiveCourseId = isEdit ? test.course_id : courseId;

    const updateField = (field, value) => {
        setForm(prev => ({
            ...prev,
            [field]: value
        }));
    };

    const handleSubmit = async (e) => {
        e.preventDefault();
        setError(null);

        if (!effectiveCourseId) {
            setError('Не удалось определить курс для теста');
            return;
        }

        const payload = {
            name: form.name?.trim() || '',
            description: form.description || '',
            available_from: form.available_from.replace('T', ' '),
            available_until: form.available_until.replace('T', ' '),
            duration_limit: Number(form.duration_limit),
            attempts_limit: Number(form.attempts_limit),
            resulting_attempt: form.resulting_attempt,
            result_view_mode: form.result_view_mode,
            course_id: effectiveCourseId,
            author_id: user.id
        };

        setSaving(true);
        try {
            if (isEdit) {
                await updateTest(effectiveCourseId, test.id, payload);
            } else {
                await createTest(effectiveCourseId, payload);
            }

            onSaved && onSaved();
        } catch (err) {
            setError(err.message || 'Не удалось сохранить тест');
        } finally {
            setSaving(false);
        }
    };

    return (
        <>
            <div className="entity-overlay" onClick={onClose}>
                <div className="entity-panel" onClick={(e) => e.stopPropagation()}>
                    <div className="entity-header">
                        <h2 className="entity-title">
                            {isEdit ? 'Редактирование теста' : 'Создание теста'}
                        </h2>
                        <button className="entity-close" onClick={onClose}>×</button>
                    </div>

                    <form className="entity-form" onSubmit={handleSubmit}>
                        <label className="entity-label">Название теста:</label>
                        <LimitedTextarea
                            value={form.name}
                            onChange={(e) => updateField('name', e.target.value)}
                            maxLength={200}
                            placeholder="Введите название теста"
                        />

                        <label className="entity-label">Описание:</label>
                        <LimitedTextarea
                            value={form.description}
                            onChange={(e) => updateField('description', e.target.value)}
                            placeholder="Описание (необязательно)"
                        />

                        <label className="entity-label">Период доступности:</label>
                        <div className="entity-row">
                            <input
                                type="datetime-local"
                                className="entity-input"
                                value={form.available_from}
                                onChange={(e) => updateField('available_from', e.target.value)}
                            />
                            <input
                                type="datetime-local"
                                className="entity-input"
                                value={form.available_until}
                                onChange={(e) => updateField('available_until', e.target.value)}
                            />
                        </div>

                        <label className="entity-label">Время прохождения (минут):</label>
                        <input
                            type="number"
                            min="1"
                            max={120}
                            className="entity-input"
                            value={form.duration_limit}
                            onChange={(e) => updateField('duration_limit', e.target.value)}
                        />

                        <label className="entity-label">Количество попыток:</label>
                        <input
                            type="number"
                            min="1"
                            max={15}
                            className="entity-input"
                            value={form.attempts_limit}
                            onChange={(e) => updateField('attempts_limit', e.target.value)}
                        />

                        <label className="entity-label">Результат:</label>
                        <select
                            className="entity-input"
                            value={form.resulting_attempt}
                            onChange={(e) => updateField('resulting_attempt', e.target.value)}
                        >
                            <option value="best">Лучшая попытка</option>
                            <option value="last">Последняя попытка</option>
                        </select>

                        <label className="entity-label">Режим просмотра результата:</label>
                        <select
                            className="entity-input"
                            value={form.result_view_mode}
                            onChange={(e) => updateField('result_view_mode', e.target.value)}
                        >
                            <option value="only_points">Только итоговый балл</option>
                            <option value="incorrect_answers">Неправильные ответы</option>
                            <option value="with_details">Детальный результат</option>
                        </select>

                        <div className="entity-actions">
                            <button type="submit" className="entity-save" disabled={saving}>
                                {isEdit ? 'Сохранить' : 'Создать'}
                            </button>
                            <button type="button" className="entity-cancel" onClick={onClose} disabled={saving}>
                                Отмена
                            </button>
                        </div>
                    </form>
                </div>
            </div>

            {error && <ErrorMessage message={error} onClose={() => setError(null)} />}
        </>
    );
}

function initForm(test) {
    if (!test) {
        return {
            name: '',
            description: '',
            available_from: '',
            available_until: '',
            duration_limit: 1,
            attempts_limit: 1,
            resulting_attempt: 'best',
            result_view_mode: 'only_points'
        };
    }

    return {
        name: test.name || '',
        description: test.description || '',
        available_from: (test.available_from || '').replace(' ', 'T'),
        available_until: (test.available_until || '').replace(' ', 'T'),
        duration_limit: test.duration_limit ?? 1,
        attempts_limit: test.attempts_limit ?? 1,
        resulting_attempt: test.resulting_attempt || 'best',
        result_view_mode: test.result_view_mode || 'only_points'
    };
}

export function TestInfo({ test, author, course }) {
    const [selectedAuthor, setSelectedAuthor] = useState(null);

    if (!test) return null;

    const formatDate = (str) => {
        const d = new Date(str);
        return d.toLocaleString('ru-RU', {
            day: '2-digit',
            month: 'long',
            year: 'numeric',
            hour: '2-digit',
            minute: '2-digit'
        });
    };

    const getMinuteWord = (n) => {
        if (n % 10 === 1 && n % 100 !== 11) return 'минута';
        if ([2, 3, 4].includes(n % 10) && ![12, 13, 14].includes(n % 100)) return 'минуты';
        return 'минут';
    };

    const now = new Date();
    const available =
        now >= new Date(test.available_from) &&
        now <= new Date(test.available_until);

    const viewModeText = {
        only_points: 'Только баллы',
        incorrect_answers: 'Ошибки',
        with_details: 'Подробно'
    }[test.result_view_mode] || '—';

    return (
        <div className="test-info-wrapper">
            <div className="test-auth-course-line">
                {author && (
                    <div className="test-author-block" onClick={() => setSelectedAuthor(author)}>
                        <div className="ac-title">
                            {author.surname} {author.name} {author.middle_name}
                        </div>
                        <div className="ac-subtitle">Автор теста</div>
                    </div>
                )}

                {course && (
                    <div className="test-course-block">
                        <div className="ac-title">{course.name}</div>
                        <div className="ac-subtitle">Курс</div>
                    </div>
                )}
            </div>

            <div className="test-info-grid">
                <div className="test-info-column">
                    <div className="info-row">
                        <div className="info-card small">
                            <Trophy size={18} className="info-icon green" />
                            <div className="info-text">
                                <div className="info-value">{test.max_points}</div>
                                <div className="info-label">Максимум</div>
                            </div>
                        </div>

                        <div className="info-card small">
                            <Clock size={18} className="info-icon blue" />
                            <div className="info-text">
                                <div className="info-value">
                                    {test.duration_limit} {getMinuteWord(test.duration_limit)}
                                </div>
                                <div className="info-label">Время</div>
                            </div>
                        </div>

                        <div className="info-card small">
                            <Repeat size={18} className="info-icon green" />
                            <div className="info-text">
                                <div className="info-value">{test.attempts_limit}</div>
                                <div className="info-label">Попытки</div>
                            </div>
                        </div>
                    </div>

                    <div className="info-row">
                        <div className={`info-card wide ${available ? '' : 'info-card-red'}`}>
                            <CalendarDays
                                size={18}
                                className={`info-icon ${available ? 'blue' : 'red'}`}
                            />
                            <div className="info-text">
                                <div className="info-value">
                                    {formatDate(test.available_from)} - {formatDate(test.available_until)}
                                </div>
                                {!available && (
                                    <div className="info-label red">Недоступен</div>
                                )}
                            </div>
                        </div>

                        <div className="info-card small">
                            <BadgeCheck size={18} className="info-icon green" />
                            <div className="info-text">
                                <div className="info-value">
                                    {test.resulting_attempt === 'last' ? 'Последний' : 'Лучший'}
                                </div>
                                <div className="info-label">Результат</div>
                            </div>
                        </div>

                        <div className="info-card small">
                            <Eye size={18} className="info-icon blue" />
                            <div className="info-text">
                                <div className="info-value">{viewModeText}</div>
                                <div className="info-label">Вид результата</div>
                            </div>
                        </div>
                    </div>
                </div>

                <div className="test-description-column">
                    <div className="test-block">
                        <h3>Описание</h3>
                        <div className="test-description">
                            {test.description || <i>Описание отсутствует</i>}
                        </div>
                    </div>
                </div>
            </div>

            {selectedAuthor && (
                <TeacherViewPanel
                    item={selectedAuthor}
                    readOnly
                    onClose={() => setSelectedAuthor(null)}
                />
            )}
        </div>
    );
}

export function TestResults({ courseId, test }) {
    const testId = test.id;

    const [groups, setGroups] = useState([]);
    const [selectedGroup, setSelectedGroup] = useState("all");

    const [avg, setAvg] = useState(null);
    const [avgTime, setAvgTime] = useState(null);

    const [students, setStudents] = useState([]);
    const [loadingStudents, setLoadingStudents] = useState(false);

    const [selectedStudent, setSelectedStudent] = useState(null);
    const [selectedStudentName, setSelectedStudentName] = useState(null);
    const [studentAttempts, setStudentAttempts] = useState(null);

    useEffect(() => {
        const load = async () => {
            try {
                const gr = await getCourseGroups(courseId);
                setGroups(gr);
            } catch {}
        };
        load();
    }, [courseId]);

    useEffect(() => {
        const loadAvg = async () => {
            try {
                if (selectedGroup === "all") {
                    const a = await getTestAvgResults(courseId, testId);
                    const t = await getTestAvgTime(courseId, testId);
                    setAvg(a);
                    setAvgTime(t);
                } else {
                    const a = await getGroupAvgResults(courseId, testId, selectedGroup);
                    const t = await getGroupAvgTime(courseId, testId, selectedGroup);
                    setAvg(a);
                    setAvgTime(t);
                }
            } catch {}
        };
        loadAvg();
    }, [courseId, testId, selectedGroup]);

    useEffect(() => {
        if (selectedGroup === "all") {
            setStudents([]);
            return;
        }

        const load = async () => {
            setLoadingStudents(true);
            try {
                const res = await getGroupResults(courseId, testId, selectedGroup);

                const enriched = [];
                for (const r of res) {
                    const u = await getUserById(r.user_id);

                    const fullName = [
                        u.surname,
                        u.name,
                        u.middle_name || ""
                    ].join(" ").trim();

                    enriched.push({
                        ...r,
                        name: fullName
                    });
                }
                setStudents(enriched);
            } finally {
                setLoadingStudents(false);
            }
        };

        load();
    }, [selectedGroup, courseId, testId]);

    const openStudentAttempts = async (s) => {
        try {
            setSelectedStudent(s.user_id);
            setSelectedStudentName(s.name);

            const attempts = await getAttempts(courseId, testId, s.user_id);
            setStudentAttempts(attempts);
        } catch {}
    };

    const backToList = () => {
        setSelectedStudent(null);
        setSelectedStudentName(null);
        setStudentAttempts(null);
    };

    if (selectedStudent) {
        return (
            <div className="tr-student-view">
                <div className="tr-student-header">
                    <button className="tr-back-btn" onClick={backToList}>
                        ← Назад
                    </button>
                    <div className="tr-student-name">{selectedStudentName}</div>
                </div>

                <StudentAttemptsPanel
                    courseId={courseId}
                    test={test}
                    testId={testId}
                    studentId={selectedStudent}
                    attempts={studentAttempts}
                />
            </div>
        );
    }

    return (
        <div className="tr-wrapper">
            <div className="tr-top-row">
                <div className="tr-box">
                    <div className="tr-box-title">Средний результат</div>

                    {avg && avg.avg_percentage != null && avg.avg_points != null ? (
                        <div className="tr-box-value">
                            {avg.avg_percentage}% • {avg.avg_points}/{test.max_points}
                        </div>
                    ) : (
                        <div className="tr-box-value tr-empty">нет информации</div>
                    )}
                </div>

                <div className="tr-box">
                    <div className="tr-box-title">Среднее время</div>

                    {avgTime && avgTime.avg_minutes != null && avgTime.avg_seconds != null ? (
                        <div className="tr-box-value">
                            {avgTime.avg_minutes} мин • {avgTime.avg_seconds} сек
                        </div>
                    ) : (
                        <div className="tr-box-value tr-empty">нет информации</div>
                    )}
                </div>

                <div className="tr-select-wrapper">
                    <select
                        className="tr-select"
                        value={selectedGroup}
                        onChange={(e) => setSelectedGroup(e.target.value)}
                    >
                        <option value="all">Все группы</option>
                        {groups.map((g) => (
                            <option key={g.id} value={g.id}>{g.name}</option>
                        ))}
                    </select>
                </div>
            </div>

            {selectedGroup !== "all" && (
                <div className="tr-students-list">

                    {loadingStudents && <div className="tr-loading">Загрузка...</div>}

                    {!loadingStudents && students.map((s, index) => (
                        <div
                            key={index}
                            className="tr-student-card"
                            onClick={() => openStudentAttempts(s)}
                        >
                            <span className="tr-student-name-inline">{s.name}</span>
                            <span className="tr-sep">•</span>
                            <span className="tr-val">{s.points}/{s.max_points}</span>
                            <span className="tr-sep">•</span>
                            <span className="tr-val">{Math.round(s.percentage)}%</span>
                        </div>
                    ))}

                    {!loadingStudents && students.length === 0 && (
                        <div className="tr-empty">нет информации</div>
                    )}
                </div>
            )}
        </div>
    );
}
