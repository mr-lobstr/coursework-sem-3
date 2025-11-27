import { Link, useLocation } from 'react-router-dom';

import { getAdmins } from '../api/admins';
import { getTeachers } from '../api/teachers';
import { getSubjects } from '../api/subjects';
import { getGroups } from '../api/groups';

import EntityPanel from '../panels/entityPanel';

import AdminViewPanel from '../panels/adminView';
import AdminEditPanel from '../panels/adminEdit';

import TeacherViewPanel from '../panels/teacherView';
import TeacherEditPanel from '../panels/teacherEdit';

import SubjectViewPanel from '../panels/subjectView';
import SubjectEditPanel from '../panels/subjectEdit';

import GroupEditPanel from '../panels/groupEdit';
import GroupViewPanel from '../panels/groupView';

import StudentsPanel from '../panels/studentsPanel';

import '../pages-styles/adminPage.css';

export default function AdminPage() {
    const location = useLocation();
    const tab = location.pathname.split('/')[2] || 'admins';

    const tabs = [
        { id: 'admins',   label: 'Администраторы' },
        { id: 'teachers', label: 'Преподаватели' },
        { id: 'students', label: 'Студенты' },
        { id: 'groups',   label: 'Группы' },
        { id: 'subjects', label: 'Предметы' }
    ];

    return (
        <div className="admin-content">
            <div className="admin-tabs">
                {tabs.map((t, i) => (
                    <div key={t.id} className="admin-tab-wrapper">
                        <Link
                            to={`/admin-page/${t.id}`}
                            className={'admin-tab' + (tab === t.id ? ' active' : '')}
                        >
                            {t.label}
                        </Link>

                        {i < tabs.length - 1 && (
                            <div className="admin-tab-separator">•</div>
                        )}
                    </div>
                ))}
            </div>

            <TabsRouter tab={tab} />
        </div>
    );
}


function TabsRouter({ tab }) {
    switch (tab) {
        case 'admins':
            return (
                <EntityPanel
                    title="Администраторы"
                    sortOptions={[
                        { value: 'id', label: 'ID' },
                        { value: 'surname', label: 'Фамилия' },
                        { value: 'name', label: 'Имя' },
                        { value: 'middle_name', label: 'Отчество' },
                        { value: 'position', label: 'Должность' }
                    ]}
                    getItems={getAdmins}
                    renderItem={(a, onClick) => (
                        <div className="entity-item" onClick={onClick} key={a.id}>
                            {a.surname} {a.name} {a.middle_name || ''} —{' '}
                            <span style={{ color: '#6b7280' }}>{a.login}</span>
                        </div>
                    )}
                    ViewPanel={AdminViewPanel}
                    EditPanel={AdminEditPanel}
                />
            );

        case 'teachers':
            return (
                <EntityPanel
                    title="Преподаватели"
                    sortOptions={[
                        { value: 'id', label: 'ID' },
                        { value: 'surname', label: 'Фамилия' },
                        { value: 'name', label: 'Имя' },
                        { value: 'middle_name', label: 'Отчество' }
                    ]}
                    getItems={getTeachers}
                    renderItem={(t, onClick) => (
                        <div className="entity-item" onClick={onClick} key={t.id}>
                            {t.surname} {t.name} {t.middle_name || ''} —{' '}
                            <span style={{ color: '#6b7280' }}>{t.login}</span>
                        </div>
                    )}
                    ViewPanel={TeacherViewPanel}
                    EditPanel={TeacherEditPanel}
                />
            );

        case 'students':
            return <StudentsPanel />;

        case 'subjects':
            return (
                <EntityPanel
                    title="Предметы"
                    sortOptions={[
                        { value: 'id', label: 'ID' },
                        { value: 'name', label: 'Название' }
                    ]}
                    getItems={getSubjects}
                    renderItem={(s, onClick) => (
                        <div className="entity-item" onClick={onClick} key={s.id}>
                            {s.name}
                        </div>
                    )}
                    ViewPanel={SubjectViewPanel}
                    EditPanel={SubjectEditPanel}
                />
            );

        case 'groups':
            return (
                <EntityPanel
                    title="Группы"
                    sortOptions={[
                        { value: 'id', label: 'ID' },
                        { value: 'name', label: 'Название' }
                    ]}
                    getItems={getGroups}
                    renderItem={(g, onClick) => (
                        <div className="entity-item" onClick={onClick} key={g.id}>
                            {g.name}
                        </div>
                    )}
                    ViewPanel={GroupViewPanel}
                    EditPanel={GroupEditPanel}
                />
            );

        default:
            return null;
    }
}