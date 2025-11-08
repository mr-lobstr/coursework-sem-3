import { getSubjects } from '../api/subjects';
import SubjectPanel from '../components/subjectPanel';
import SubjectEditPanel from '../components/subjectEditPanel';
import EntityPage from '../components/entityPage';

export default function Subjects() {
    return (
        <EntityPage
            title="Предметы"
            sortOptions={[
                { value: 'id', label: 'ID' },
                { value: 'name', label: 'Название' },
            ]}
            getItems={getSubjects}
            renderItem={(subject, onClick) => (
                <div
                    key={subject.id}
                    className="faculty-item"
                    onClick={onClick}
                >
                    {subject.name}
                </div>
            )}
            ViewPanel={SubjectPanel}
            EditPanel={SubjectEditPanel}
        />
    );
}
