import { useEffect, useState } from 'react';
import { useAuth } from '../context/auth';
import { deleteStudent, getStudentDataById } from '../api/students';
import { getGroupById } from '../api/groups';

import StudentEditPanel from '../panels/studentEdit';
import GroupViewPanel from '../panels/groupView';

import ErrorMessage from '../components/errorMessage';

import '../panels-styles/entityCommon.css';
import '../panels-styles/entityView.css';

export default function StudentViewPanel({ item, onClose, onUpdated, readOnly = false }) {
    const student = item;
    const { user } = useAuth();

    const [data, setData] = useState(null);
    const [group, setGroup] = useState(null);
    const [showEdit, setShowEdit] = useState(false);
    const [showGroup, setShowGroup] = useState(false);
    const [error, setError] = useState(null);

    useEffect(() => {
        const load = async () => {
            try {
                const d = await getStudentDataById(student.id);
                setData(d);

                const g = await getGroupById(d.group_id);
                setGroup(g);
            } catch (e) {
                console.error('Ошибка загрузки данных студента:', e.message);
            }
        };
        load();
    }, [student.id]);

    const handleDelete = async () => {
        try {
            await deleteStudent(student.id);
            onUpdated && onUpdated();
            onClose();
        } catch (e) {
            setError('Не удалось удалить студента');
        }
    };

    if (!student) return null;

    if (showEdit) {
        return (
            <StudentEditPanel
                student={student}
                studentData={data}
                defaultGroup={group}
                onClose={() => setShowEdit(false)}
                onSaved={() => {
                    onUpdated && onUpdated();
                    onClose();
                }}
            />
        );
    }

    return (
        <>
            <div className="entity-overlay" onClick={onClose}>
                <div className="entity-panel" onClick={(e) => e.stopPropagation()}>
                    <div className="entity-header">
                        <h2 className="entity-title">
                            {student.surname} {student.name} {student.middle_name}
                        </h2>
                        <button
                            className="entity-close"
                            onClick={onClose}
                        >
                            ×
                        </button>
                    </div>

                    <div className="entity-description">
                        <strong>Логин:</strong> {student.login}
                    </div>

                    {data && (
                        <>
                            <div className="entity-description">
                                <strong>Группа:</strong>{' '}
                                {group ? (
                                    <span
                                        className="entity-link"
                                        onClick={() => setShowGroup(true)}
                                    >
                                        {group.name}
                                    </span>
                                ) : (
                                    'Загрузка...'
                                )}
                            </div>

                            <div className="entity-description">
                                <strong>Дата поступления:</strong> {data.enrollment_date}
                            </div>
                        </>
                    )}

                    {!readOnly && user?.role_id && (
                        <div className="entity-actions">
                            <button className="entity-edit" onClick={() => setShowEdit(true)}>
                                Редактировать
                            </button>

                            <button className="entity-delete" onClick={handleDelete}>
                                Удалить
                            </button>
                        </div>
                    )}
                </div>
            </div>

            {showGroup && group && (
                <GroupViewPanel
                    item={group}
                    readOnly
                    onClose={() => setShowGroup(false)}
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
