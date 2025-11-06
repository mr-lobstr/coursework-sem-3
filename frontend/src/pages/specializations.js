import { getSpecializations } from '../api/specializations';
import SpecializationPanel from '../components/specializationPanel';
import SpecializationEditPanel from '../components/specializationEditPanel';
import EntityPage from '../components/entityPage';

export default function Specializations() {
    return (
        <EntityPage
            title="Направления"
            sortOptions={[
                { value: 'id', label: 'ID' },
                { value: 'code', label: 'Код' },
                { value: 'name', label: 'Название' },
            ]}
            getItems={getSpecializations}
            renderItem={(spec, onClick) => (
                <div key={spec.id} className="faculty-item" onClick={onClick}>
                    {spec.code} — {spec.name}
                </div>
            )}
            ViewPanel={SpecializationPanel}
            EditPanel={SpecializationEditPanel}
        />
    );
}
