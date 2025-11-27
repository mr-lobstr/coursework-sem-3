import { useEffect, useState } from 'react';
import { useAuth } from '../context/auth';

import { createTest, updateTest } from '../api/tests';
import { LimitedInput, LimitedTextarea } from '../components/limitedInput';
import ErrorMessage from '../components/errorMessage';

import '../panels-styles/entityCommon.css';
import '../panels-styles/entityEdit.css';

export default function TestEdit({ test, courseId, onClose, onSaved }) {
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
            console.error('Ошибка сохранения теста:', err);
            setError(err.message || 'Не удалось сохранить тест');
        } finally {
            setSaving(false);
        }
    };

    return (
        <>
            <div className="entity-overlay" onClick={onClose}>
                <div
                    className="entity-panel"
                    onClick={(e) => e.stopPropagation()}
                >
                    <div className="entity-header">
                        <h2 className="entity-title">
                            {isEdit ? 'Редактирование теста' : 'Создание теста'}
                        </h2>
                        <button 
                            className="entity-close"
                            onClick={onClose}
                            aria-label="Закрыть"
                        >
                            ×
                        </button>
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
                            <button
                                type="submit"
                                className="entity-save"
                                disabled={saving}
                            >
                                {isEdit ? 'Сохранить' : 'Создать'}
                            </button>
                            <button
                                type="button"
                                className="entity-cancel"
                                onClick={onClose}
                                disabled={saving}
                            >
                                Отмена
                            </button>
                        </div>
                    </form>
                </div>
            </div>

            {error && (
                <ErrorMessage
                    message={error}
                    onClose={() => setError(null)}
                />
            )}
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
