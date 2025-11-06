import EntityPage from '../components/entityPage';
import { getFaculties } from '../api/faculties';
import FacultyPanel from '../components/facultyPanel';
import FacultyEditPanel from '../components/facultyEditPanel';

export default function Home() {
    return (
        <EntityPage
            title="Факультеты"
            sortOptions={[
                { value: 'id', label: 'ID' },
                { value: 'name', label: 'Название' },
            ]}
            getItems={getFaculties}
            renderItem={(faculty, onClick) => (
                <div
                    key={faculty.id}
                    className="faculty-item"
                    onClick={onClick}
                >
                    {faculty.name}
                </div>
            )}
            ViewPanel={FacultyPanel}
            EditPanel={FacultyEditPanel}
        />
    );
}
