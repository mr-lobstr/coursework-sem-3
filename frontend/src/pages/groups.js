import { getGroups } from '../api/groups';
import GroupPanel from '../components/groupPanel';
import GroupEditPanel from '../components/groupEditPanel';
import EntityPage from '../components/entityPage';

export default function Groups() {
    return (
        <EntityPage
            title="Группы"
            sortOptions={[
                { value: 'id', label: 'ID' },
                { value: 'name', label: 'Название' },
                { value: 'start_year', label: 'Год начала' },
            ]}
            getItems={getGroups}
            renderItem={(group, onClick) => (
                <div
                    key={group.id}
                    className="faculty-item"
                    onClick={onClick}
                >
                    <div style={{ fontWeight: 500 }}>{group.name}</div>
                    <div style={{ fontSize: '13px', color: '#6b7280' }}>
                        {group.start_year} · {group.education_level === 'bachelor' ? 'Бакалавриат' : 'Специалитет'}
                    </div>
                </div>
            )}
            ViewPanel={GroupPanel}
            EditPanel={GroupEditPanel}
        />
    );
}
