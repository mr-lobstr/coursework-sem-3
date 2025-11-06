import { getAdmins } from '../api/admins';
import AdminPanel from '../components/adminPanel';
import AdminEditPanel from '../components/adminEditPanel';
import EntityPage from '../components/entityPage';

export default function Admins() {
    return (
        <EntityPage
            title="Администраторы"
            sortOptions={[
                { value: 'id', label: 'ID' },
                { value: 'surname', label: 'Фамилия' },
                { value: 'name', label: 'Имя' },
                { value: 'login', label: 'Логин' },
            ]}
            getItems={getAdmins}
            renderItem={(admin, onClick) => (
                <div
                    key={admin.id}
                    className="faculty-item"
                    onClick={onClick}
                >
                    {admin.surname} {admin.name} {admin.middle_name} — {admin.position}
                </div>
            )}
            ViewPanel={AdminPanel}
            EditPanel={AdminEditPanel}
        />
    );
}
