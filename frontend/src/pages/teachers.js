import { getUsers } from '../api/user';
import TeacherPanel from '../components/teacherPanel';
import TeacherEditPanel from '../components/teacherEditPanel';
import EntityPage from '../components/entityPage';

export default function Teachers() {
    return (
        <EntityPage
            title="Преподаватели"
            sortOptions={[
                { value: 'id', label: 'ID' },
                { value: 'surname', label: 'Фамилия' },
                { value: 'name', label: 'Имя' },
            ]}
            getItems={(params) => getUsers({ ...params, role: 'teacher' })}
            renderItem={(teacher, onClick) => (
                <div
                    key={teacher.id}
                    className="faculty-item"
                    onClick={onClick}
                >
                    {teacher.surname} {teacher.name} {teacher.middle_name}
                </div>
            )}
            ViewPanel={TeacherPanel}
            EditPanel={TeacherEditPanel}
        />
    );
}
