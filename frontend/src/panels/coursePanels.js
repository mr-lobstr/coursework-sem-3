import { useState, useEffect, useMemo } from 'react';
import { useAuth } from '../context/auth';
import { createCourse, updateCourse } from '../api/courses';
import { getSubjects } from '../api/subjects';
import { LimitedInput, LimitedTextarea } from '../components/limitedInput';
import { Edit3 } from 'lucide-react';
import { EntityPickerPanel } from './entityPanels';

import ErrorMessage from '../components/errorMessage';
import CourseCard from "../components/courseCard";

import '../panels-styles/entityCommon.css';
import '../panels-styles/entityEdit.css';
import "../panels-styles/courseList.css";

export function CourseEditPanel({ course, onClose, onSaved }) {
    const { user } = useAuth();

    const isEdit = !!course;

    const [name, setName] = useState('');
    const [semester, setSemester] = useState('');
    const [description, setDescription] = useState('');
    const [subject, setSubject] = useState(null);

    const [showSubjectPicker, setShowSubjectPicker] = useState(false);

    const [error, setError] = useState(null);
    const [loading, setLoading] = useState(false);

    useEffect(() => {
        if (isEdit) {
            setName(course.name || '');
            setSemester(String(course.semester_number || ''));
            setDescription(course.description || '');
            setSubject(course.subject || null);
        }
    }, [isEdit, course]);

    const validateSemester = (value) => {
        const num = Number(value);
        return Number.isInteger(num) && num >= 1 && num <= 12;
    };

    const handleSave = async (e) => {
        e.preventDefault();
        setError(null);

        if (!name.trim()) {
            setError('Введите название курса');
            return;
        }
        if (!semester.trim() || !validateSemester(semester)) {
            setError('Семестр должен быть числом от 1 до 12');
            return;
        }
        if (!subject) {
            setError('Выберите предмет для курса');
            return;
        }

        const payload = {
            name,
            subject_id: subject.id,
            semester_number: Number(semester),
            description: description || null
        };

        setLoading(true);
        try {
            if (isEdit) {
                await updateCourse(course.id, payload);
            } else {
                payload.author_id = user.id;
                await createCourse(payload);
            }

            onSaved && onSaved();
        } catch {
            setError(isEdit ? 'Не удалось сохранить изменения' : 'Не удалось создать курс');
        } finally {
            setLoading(false);
        }
    };

    return (
        <>
            <div className="entity-overlay" onClick={onClose}>
                <div
                    className="entity-panel course-edit-wide"
                    onClick={(e) => e.stopPropagation()}
                >
                    <div className="entity-header">
                        <h2 className="entity-title">
                            {isEdit ? 'Редактирование курса' : 'Создание курса'}
                        </h2>
                        <button
                            className="entity-close"
                            onClick={onClose}
                        >
                            ×
                        </button>
                    </div>

                    <form onSubmit={handleSave} className="entity-form">

                        <label className="entity-label">Название курса:</label>
                        <LimitedTextarea
                            value={name}
                            onChange={(e) => setName(e.target.value)}
                            maxLength={200}
                            placeholder="Введите название"
                        />

                        <label className="entity-label">Предмет:</label>
                        <div className="input-with-button">
                            <input
                                type="text"
                                readOnly
                                value={subject?.name || 'Не выбран'}
                            />
                            <button
                                type="button"
                                className="edit-small-btn"
                                onClick={() => setShowSubjectPicker(true)}
                                title="Выбрать предмет"
                            >
                                <Edit3 size={16} />
                            </button>
                        </div>

                        <label className="entity-label">Семестр (1–12):</label>
                        <LimitedInput
                            value={semester}
                            onChange={(e) => setSemester(e.target.value)}
                            placeholder="Напр. 3"
                            maxLength={2}
                            type="text"
                        />

                        <label className="entity-label">Описание:</label>
                        <LimitedTextarea
                            value={description}
                            onChange={(e) => setDescription(e.target.value)}
                            placeholder="Описание (необязательно)"
                        />

                        <div className="entity-actions">
                            <button
                                type="submit"
                                className="entity-save"
                                disabled={loading}
                            >
                                {isEdit ? 'Сохранить' : 'Создать'}
                            </button>
                            <button
                                type="button"
                                className="entity-cancel"
                                onClick={onClose}
                                disabled={loading}
                            >
                                Отмена
                            </button>
                        </div>
                    </form>
                </div>
            </div>

            {showSubjectPicker && (
                <EntityPickerPanel
                    title="Выберите предмет"
                    fetchItems={getSubjects}
                    item={(s) => s.name}
                    onSelect={(s) => setSubject(s)}
                    onClose={() => setShowSubjectPicker(false)}
                />
            )}

            {error && (
                <ErrorMessage
                    message={error}
                    onClose={() => setError(null)}
                />
            )}
        </>
    );
}

export function CourseListPanel({
    courses,
    subjects,
    authors,
    search,
    semester,
    subject,
    onOpenCourse,
    onOpenSubject,
    onOpenAuthor
}) {
    const filteredCourses = useMemo(() => {
        return courses.filter(c => {
            if (search && !c.name.toLowerCase().includes(search.toLowerCase()))
                return false;

            if (semester !== "all" && c.semester_number !== Number(semester))
                return false;

            if (subject !== "all" && c.subject_id !== Number(subject))
                return false;

            return true;
        });
    }, [courses, search, semester, subject]);


    return (
        <div className="course-list-panel">
            {filteredCourses.length ? (
                <div className="course-list-grid">
                    {filteredCourses.map(course => (
                        <CourseCard
                            key={course.id}
                            course={course}
                            subject={subjects[course.subject_id]}
                            author={authors[course.author_id]}
                            isAuthor={false}
                            onOpenCourse={() => onOpenCourse(course.id)}
                            onOpenSubject={() => onOpenSubject(course.subject_id)}
                            onOpenAuthor={() => onOpenAuthor(course.author_id)}
                        />
                    ))}
                </div>
            ) : (
                <div className="course-list-empty">Курсов не найдено</div>
            )}
        </div>
    );
}
