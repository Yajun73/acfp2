<?php
	require_once("../php_python.php"); 
	$opt = $_GET['opt'];

	switch ($opt)
	{
		case "btn_get_ddm_values":
			$ret = ppython("ddm::btn_get_ddm_values");
			echo $ret;
			break;			

		case "btn_set_tx_power":
			$tx_power_val 	= $_GET['tx_power_val'];
			$ret = ppython("ddm::btn_set_tx_power", $tx_power_val);
			echo $ret;
			break;

		case "btn_set_mdio_val":
			$mdio_reg = $_GET['mdio_reg'];
			$mdio_val = $_GET['mdio_val'];
			// $ret = ppython("ddm::btn_set_mdio_val", $mdio_reg, $mdio_val);
			$ret = ppython("ddm::btn_set_mdio_val1", $mdio_reg, $mdio_val);
			
			echo $ret;
			break;

		case "btn_get_mdio_val":
			$mdio_reg = $_GET['mdio_reg'];
			$ret = ppython("ddm::btn_get_mdio_val", $mdio_reg);
			echo $ret;
			break;

		default:
			echo "null";
	}

?>