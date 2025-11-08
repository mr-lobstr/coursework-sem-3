// src/components/studentPanel.js
import { useEffect, useState } from 'react';
import { useAuth } from '../context/AuthContext';
import { deleteStudent, getStudentDataById } from '../api/students';
import { getGroupById } from '../api/groups';
import GroupPanel from './groupPanel';
import StudentEditPanel from './studentEditPanel';
import '../components-styles/facultyPanel.css';

export default function StudentPanel({ item, onClose, onUpdated, readOnly = false }) {
    const student = item;
    const { user } = useAuth();
    const [studentData, setStudentData] = useState(null);
    const [group, setGroup] = useState(null);
    const [showEdit, setShowEdit] = useState(false);
    const [showGroupPanel, setShowGroupPanel] = useState(false);
    const [error, setError] = useState(null);

    useEffect(() => {
        const load = async () => {
            try {
                const data = await getStudentDataById(student.id);
                setStudentData(data);
                const g = await getGroupById(data.group_id);
                setGroup(g);
            } catch (err) {
                console.error('Ошибка загрузки данных студента:', err.message);
            }
        };
        load();
    }, [student.id]);

    const handleDelete = async () => {
        try {
            await deleteStudent(student.id);
            onUpdated && onUpdated();
            onClose();
        } catch (err) {
            setError('Ошибка при удалении студента');
        }
    };

    if (!student) return null;

    if (showEdit) {
        return (
            <StudentEditPanel
                item={{ ...student, ...studentData }}
                onClose={() => setShowEdit(false)}
                onSaved={() => {
                    onUpdated && onUpdated();
                    onClose();
                }}
                defaultGroup={group}
            />
        );
    }

    return (
        <div className="faculty-overlay" onClick={onClose}>
            <div className="faculty-panel" onClick={e => e.stopPropagation()}>
                <button className="faculty-close" onClick={onClose}>×</button>

                <div className="faculty-title">
                    {student.surname} {student.name} {student.middle_name}
                </div>

                <div className="faculty-description">
                    <strong>Логин:</strong> {student.login}
                </div>

                {studentData && (
                    <>
                        <div className="faculty-description">
                            <strong>Группа:</strong>{' '}
                            {group ? (
                                <span className="link-like" onClick={() => setShowGroupPanel(true)}>
                                    {group.name}
                                </span>
                            ) : (
                                'Загрузка...'
                            )}
                        </div>

                        <div className="faculty-description">
                            <strong>Дата поступления:</strong> {studentData.enrollment_date}
                        </div>

                        <div className="faculty-description">
                            <strong>Форма обучения:</strong> {studentData.education_form}
                        </div>
                    </>
                )}

                {!readOnly && (
                    <div className="faculty-actions">
                        <button className="faculty-edit" onClick={() => setShowEdit(true)}>
                            Редактировать
                        </button>
                        <button className="faculty-delete" onClick={handleDelete}>
                            Удалить
                        </button>
                    </div>
                )}

                {error && <div className="faculty-error">{error}</div>}
            </div>

            {showGroupPanel && group && (
                <GroupPanel
                    item={group}
                    readOnly
                    onClose={() => setShowGroupPanel(false)}
                />
            )}
        </div>
    );
}
